#include "platform/windows/desktop_icon_area.h"

#include <QLoggingCategory>
#include <QPoint>
#include <QSize>
#include <QtGlobal>

#include <array>
#include <cwchar>
#include <windows.h>

// After windows.h: the list view messages live here.
#include <commctrl.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logIcons, "lw.platform.icons")

constexpr const wchar_t* kProgmanClass = L"Progman";
constexpr const wchar_t* kWorkerClass = L"WorkerW";
constexpr const wchar_t* kIconHostClass = L"SHELLDLL_DefView";
constexpr const wchar_t* kIconViewClass = L"SysListView32";

// The list view's own "how many items have you got". It carries no pointers,
// which is what makes it safe to send to a window belonging to Explorer:
// anything that passed a structure across would need that structure to live
// in Explorer's memory.
constexpr UINT kGetItemCount = LVM_FIRST + 4;

constexpr UINT kAskTimeoutMs = 300;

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

// The size of one icon cell, as the user's display settings have it.
[[nodiscard]] QSize iconCellSize() {
    int horizontal = 0;
    int vertical = 0;

    if (SystemParametersInfoW(SPI_ICONHORIZONTALSPACING, 0, &horizontal, 0) == FALSE) {
        horizontal = 0;
    }
    if (SystemParametersInfoW(SPI_ICONVERTICALSPACING, 0, &vertical, 0) == FALSE) {
        vertical = 0;
    }

    return {horizontal, vertical};
}

[[nodiscard]] QRect screenRectOf(HWND window) {
    RECT rect{};
    if (GetWindowRect(window, &rect) == FALSE) {
        return {};
    }

    return QRect(QPoint(rect.left, rect.top), QPoint(rect.right - 1, rect.bottom - 1));
}

}  // namespace

int iconColumnsFor(int iconCount, int rowsPerColumn) {
    if (iconCount <= 0 || rowsPerColumn <= 0) {
        return 0;
    }

    // A column that is one icon short is still a column the words have to
    // stay out of, so this rounds up.
    return (iconCount + rowsPerColumn - 1) / rowsPerColumn;
}

QRect desktopIconViewRect() {
    HWND view = findIconView();
    return view == nullptr ? QRect{} : screenRectOf(view);
}

IconArea measureDesktopIconArea(const QRect& screenPx) {
    HWND view = findIconView();
    if (view == nullptr) {
        qCDebug(logIcons) << "no icon view was found; nothing is being kept clear";
        return {};
    }

    const QRect viewRect = screenRectOf(view);
    if (viewRect.isEmpty() || (!screenPx.isEmpty() && !viewRect.intersects(screenPx))) {
        // The icons are on another screen than the one being drawn on, which
        // is the usual case for a second monitor.
        return {};
    }

    const QSize cell = iconCellSize();
    if (cell.width() <= 0 || cell.height() <= 0) {
        qCDebug(logIcons) << "the icon cell size is not available";
        return {};
    }

    DWORD_PTR count = 0;
    if (SendMessageTimeoutW(view, kGetItemCount, 0, 0, SMTO_ABORTIFHUNG, kAskTimeoutMs, &count) ==
        0) {
        qCDebug(logIcons) << "the icon view did not answer how many icons it has";
        return {};
    }

    const int rowsPerColumn = viewRect.height() / cell.height();
    const int columns = iconColumnsFor(static_cast<int>(count), rowsPerColumn);

    IconArea area;
    area.measured = true;
    area.columns = columns;
    area.columnWidthPx = cell.width();

    // The icon view starts after whatever the taskbar takes, and the window
    // the lyrics are in covers the whole screen, so that offset counts too.
    const int offset = screenPx.isEmpty() ? 0 : qMax(0, viewRect.left() - screenPx.left());
    area.leftPx = columns > 0 ? offset + columns * cell.width() : 0;

    qCInfo(logIcons) << "icons:" << count << "in" << columns << "columns of" << cell.width()
                     << "px; keeping" << area.leftPx << "px clear";
    return area;
}

}  // namespace lw::platform
