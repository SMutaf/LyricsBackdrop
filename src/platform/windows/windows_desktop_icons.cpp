#include "platform/windows/windows_desktop_icons.h"

#include <QLoggingCategory>
#include <QPoint>
#include <QRect>
#include <QSize>

#include <array>
#include <cwchar>
#include <utility>
#include <windows.h>

// These come in this order and are not to be sorted: exdisp.h describes
// interfaces built on OLE's own, which arrive with the two above it, and
// WIN32_LEAN_AND_MEAN keeps windows.h from bringing them along itself.
// clang-format off
#include <ole2.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <exdisp.h>
// clang-format on

#include <winrt/base.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logIcons, "lw.platform.icons")

// Big enough to stay sharp in a preview that is drawn at the size of the
// screen and then scaled down, small enough that two dozen of them are
// nothing to carry.
constexpr int kIconPixels = 48;

constexpr const wchar_t* kProgmanClass = L"Progman";
constexpr const wchar_t* kWorkerClass = L"WorkerW";
constexpr const wchar_t* kIconHostClass = L"SHELLDLL_DefView";
constexpr const wchar_t* kIconViewClass = L"SysListView32";

[[nodiscard]] bool hasClass(HWND window, const wchar_t* className) {
    std::array<wchar_t, 64> actual{};
    if (GetClassNameW(window, actual.data(), static_cast<int>(actual.size())) == 0) {
        return false;
    }
    return wcscmp(actual.data(), className) == 0;
}

BOOL CALLBACK findIconHost(HWND window, LPARAM parameter) {
    auto* found = reinterpret_cast<HWND*>(parameter);

    if (hasClass(window, kWorkerClass)) {
        if (HWND host = FindWindowExW(window, nullptr, kIconHostClass, nullptr)) {
            *found = host;
            return FALSE;
        }
    }

    return TRUE;
}

// The window the icons are in. It hangs off Progman on most builds and off
// one of the worker windows on the rest, which is the same split the
// wallpaper attaching has to deal with.
[[nodiscard]] HWND findIconView() {
    HWND host = nullptr;

    if (HWND progman = FindWindowW(kProgmanClass, nullptr)) {
        host = FindWindowExW(progman, nullptr, kIconHostClass, nullptr);
    }

    if (host == nullptr) {
        EnumWindows(&findIconHost, reinterpret_cast<LPARAM>(&host));
    }

    if (host == nullptr) {
        return nullptr;
    }

    return FindWindowExW(host, nullptr, kIconViewClass, nullptr);
}

// Where that window is, in pixels of the screen. The shell gives an icon's
// position in the view's own coordinates, so drawing them anywhere else
// needs to know where the view starts.
[[nodiscard]] QRect iconViewRect() {
    HWND view = findIconView();
    if (view == nullptr) {
        return {};
    }

    RECT rect{};
    if (GetWindowRect(view, &rect) == FALSE) {
        return {};
    }

    return QRect(QPoint(rect.left, rect.top), QPoint(rect.right - 1, rect.bottom - 1));
}

// A shell id list, freed the way the shell allocated it.
class Pidl {
public:
    Pidl() = default;

    explicit Pidl(PIDLIST_RELATIVE value) : m_value(value) {}

    Pidl(const Pidl&) = delete;
    Pidl& operator=(const Pidl&) = delete;

    Pidl(Pidl&& other) noexcept : m_value(std::exchange(other.m_value, nullptr)) {}

    Pidl& operator=(Pidl&& other) noexcept {
        if (this != &other) {
            reset();
            m_value = std::exchange(other.m_value, nullptr);
        }
        return *this;
    }

    ~Pidl() {
        reset();
    }

    [[nodiscard]] PIDLIST_RELATIVE get() const {
        return m_value;
    }

    [[nodiscard]] PIDLIST_RELATIVE* put() {
        reset();
        return &m_value;
    }

    explicit operator bool() const {
        return m_value != nullptr;
    }

private:
    void reset() {
        if (m_value != nullptr) {
            CoTaskMemFree(m_value);
            m_value = nullptr;
        }
    }

    PIDLIST_RELATIVE m_value = nullptr;
};

// The folder view Explorer is drawing the desktop with.
//
// It is reached through the shell's automation rather than by sending
// messages to the icon window: the view hands over positions and names in
// this process, where a message would need the structures it carries to
// live in Explorer's.
[[nodiscard]] winrt::com_ptr<IFolderView> findDesktopView() {
    winrt::com_ptr<IShellWindows> windows;
    if (FAILED(CoCreateInstance(
            CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_PPV_ARGS(windows.put())))) {
        return nullptr;
    }

    VARIANT where;
    VariantInit(&where);
    where.vt = VT_I4;
    where.lVal = CSIDL_DESKTOP;

    VARIANT nothing;
    VariantInit(&nothing);

    long handle = 0;
    winrt::com_ptr<IDispatch> desktop;
    const HRESULT found = windows->FindWindowSW(
        &where, &nothing, SWC_DESKTOP, &handle, SWFO_NEEDDISPATCH, desktop.put());

    VariantClear(&where);
    VariantClear(&nothing);

    if (FAILED(found) || desktop == nullptr) {
        return nullptr;
    }

    const auto provider = desktop.try_as<IServiceProvider>();
    if (provider == nullptr) {
        return nullptr;
    }

    winrt::com_ptr<IShellBrowser> browser;
    if (FAILED(provider->QueryService(SID_STopLevelBrowser, IID_PPV_ARGS(browser.put())))) {
        return nullptr;
    }

    winrt::com_ptr<IShellView> view;
    if (FAILED(browser->QueryActiveShellView(view.put()))) {
        return nullptr;
    }

    return view.try_as<IFolderView>();
}

[[nodiscard]] QString nameOf(const winrt::com_ptr<IShellFolder>& folder, PCUITEMID_CHILD child) {
    STRRET name{};
    if (FAILED(folder->GetDisplayNameOf(child, SHGDN_NORMAL, &name))) {
        return {};
    }

    if (name.uType == STRRET_WSTR) {
        const QString text = QString::fromWCharArray(name.pOleStr);
        CoTaskMemFree(name.pOleStr);
        return text;
    }

    if (name.uType == STRRET_CSTR) {
        return QString::fromLocal8Bit(name.cStr);
    }

    return {};
}

// A bitmap the shell handed over, as an image Qt can draw. The shell gives
// these out already multiplied by their own transparency, which is the
// format asked for here, so nothing has to be converted twice.
[[nodiscard]] QImage imageOf(HBITMAP bitmap) {
    BITMAP described{};
    if (GetObjectW(bitmap, sizeof(described), &described) == 0 || described.bmWidth <= 0 ||
        described.bmHeight <= 0) {
        return {};
    }

    QImage image(described.bmWidth, described.bmHeight, QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) {
        return {};
    }

    BITMAPINFO layout{};
    layout.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    layout.bmiHeader.biWidth = described.bmWidth;

    // Negative, so the rows arrive the way Qt holds them: top first.
    layout.bmiHeader.biHeight = -described.bmHeight;
    layout.bmiHeader.biPlanes = 1;
    layout.bmiHeader.biBitCount = 32;
    layout.bmiHeader.biCompression = BI_RGB;

    HDC screen = GetDC(nullptr);
    const int copied = GetDIBits(screen,
                                 bitmap,
                                 0,
                                 static_cast<UINT>(described.bmHeight),
                                 image.bits(),
                                 &layout,
                                 DIB_RGB_COLORS);
    ReleaseDC(nullptr, screen);

    return copied > 0 ? image : QImage{};
}

[[nodiscard]] QImage iconOf(PCIDLIST_ABSOLUTE item) {
    winrt::com_ptr<IShellItem> shellItem;
    if (FAILED(SHCreateItemFromIDList(item, IID_PPV_ARGS(shellItem.put())))) {
        return {};
    }

    const auto factory = shellItem.try_as<IShellItemImageFactory>();
    if (factory == nullptr) {
        return {};
    }

    HBITMAP bitmap = nullptr;
    const SIZE wanted{kIconPixels, kIconPixels};
    if (FAILED(factory->GetImage(wanted, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &bitmap))) {
        return {};
    }

    const QImage image = imageOf(bitmap);
    DeleteObject(bitmap);
    return image;
}

}  // namespace

WindowsDesktopIcons::WindowsDesktopIcons(QObject* parent) : IDesktopIcons(parent) {}

QList<DesktopIcon> WindowsDesktopIcons::icons() const {
    return m_icons;
}

void WindowsDesktopIcons::refresh() {
    QList<DesktopIcon> found;

    const winrt::com_ptr<IFolderView> view = findDesktopView();
    const QRect viewRect = iconViewRect();

    if (view != nullptr && !viewRect.isEmpty()) {
        int count = 0;
        POINT spacing{};

        winrt::com_ptr<IShellFolder> folder;
        Pidl desktop;

        if (SUCCEEDED(view->ItemCount(SVGIO_ALLVIEW, &count)) &&
            SUCCEEDED(view->GetSpacing(&spacing)) &&
            SUCCEEDED(view->GetFolder(IID_PPV_ARGS(folder.put()))) &&
            SUCCEEDED(SHGetKnownFolderIDList(FOLDERID_Desktop,
                                             KF_FLAG_DEFAULT,
                                             nullptr,
                                             reinterpret_cast<PIDLIST_ABSOLUTE*>(desktop.put())))) {
            found.reserve(count);

            for (int index = 0; index < count; ++index) {
                Pidl child;
                if (FAILED(view->Item(index, reinterpret_cast<PITEMID_CHILD*>(child.put()))) ||
                    !child) {
                    continue;
                }

                POINT position{};
                if (FAILED(view->GetItemPosition(reinterpret_cast<PCUITEMID_CHILD>(child.get()),
                                                 &position))) {
                    continue;
                }

                DesktopIcon icon;
                icon.name = nameOf(folder, reinterpret_cast<PCUITEMID_CHILD>(child.get()));

                // The view's own coordinates, which start at the corner of
                // the icon window rather than the corner of the screen.
                icon.cell = QRect(viewRect.topLeft() + QPoint(position.x, position.y),
                                  QSize(spacing.x, spacing.y));

                const Pidl absolute(reinterpret_cast<PIDLIST_RELATIVE>(
                    ILCombine(reinterpret_cast<PCIDLIST_ABSOLUTE>(desktop.get()),
                              reinterpret_cast<PCUIDLIST_RELATIVE>(child.get()))));
                if (absolute) {
                    icon.image = iconOf(reinterpret_cast<PCIDLIST_ABSOLUTE>(absolute.get()));
                }

                found.append(icon);
            }
        }
    }

    if (found.size() == m_icons.size()) {
        bool same = true;
        for (int index = 0; index < found.size() && same; ++index) {
            same = found.at(index).name == m_icons.at(index).name &&
                   found.at(index).cell == m_icons.at(index).cell;
        }

        if (same) {
            return;
        }
    }

    qCInfo(logIcons) << "read" << found.size() << "desktop icons";

    m_icons = found;
    emit changed();
}

std::unique_ptr<IDesktopIcons> createDesktopIcons() {
    return std::make_unique<WindowsDesktopIcons>();
}

}  // namespace lw::platform
