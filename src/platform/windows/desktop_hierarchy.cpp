#include "platform/windows/desktop_hierarchy.h"

#include <QLoggingCategory>
#include <QStringList>

#include <array>
#include <cwchar>
#include <windows.h>

namespace lw::platform {
namespace {

Q_LOGGING_CATEGORY(logDesktop, "lw.platform.desktop")

// The undocumented message that asks Explorer to split the desktop into a
// window holding the wallpaper and another holding the icons. Explorer has
// answered it since Windows 7; there is no documented equivalent.
constexpr UINT kSpawnWorkerMessage = 0x052C;

// How long to wait for Explorer to answer. It is a synchronous send, but the
// windows it creates appear slightly afterwards.
constexpr UINT kSpawnTimeoutMs = 1000;

constexpr const wchar_t* kProgmanClass = L"Progman";
constexpr const wchar_t* kWorkerClass = L"WorkerW";
constexpr const wchar_t* kIconHostClass = L"SHELLDLL_DefView";

[[nodiscard]] HWND findChildByClass(HWND parent, const wchar_t* className) {
    return FindWindowExW(parent, nullptr, className, nullptr);
}

// Asks Explorer to make the split. Two forms are sent because which one a
// given build answers has changed: older builds want a plain request, newer
// ones want the arguments the shell itself uses.
void requestDesktopSplit(HWND progman) {
    DWORD_PTR result = 0;
    SendMessageTimeoutW(progman, kSpawnWorkerMessage, 0, 0, SMTO_NORMAL, kSpawnTimeoutMs, &result);
    SendMessageTimeoutW(progman,
                        kSpawnWorkerMessage,
                        0x0000000D,
                        0x00000001,
                        SMTO_NORMAL,
                        kSpawnTimeoutMs,
                        &result);
}

struct WorkerSearch {
    // The worker window that holds the icons, and the one after it, which is
    // the one that holds the wallpaper.
    HWND iconHolder = nullptr;
    HWND wallpaperHolder = nullptr;
};

[[nodiscard]] bool hasClass(HWND window, const wchar_t* className) {
    std::array<wchar_t, 64> actual{};
    if (GetClassNameW(window, actual.data(), static_cast<int>(actual.size())) == 0) {
        return false;
    }
    return wcscmp(actual.data(), className) == 0;
}

BOOL CALLBACK enumerateTopLevel(HWND window, LPARAM parameter) {
    auto* search = reinterpret_cast<WorkerSearch*>(parameter);

    // Progman also has the icons as a child, so the class has to be checked:
    // without it Progman matches here and the search looks for a worker
    // window after Progman, where there is none.
    if (hasClass(window, kWorkerClass) && findChildByClass(window, kIconHostClass) != nullptr) {
        // This worker window holds the icons. The wallpaper is drawn by the
        // next one along, which Explorer creates immediately after it.
        search->iconHolder = window;
        search->wallpaperHolder = FindWindowExW(nullptr, window, kWorkerClass, nullptr);
        return FALSE;
    }

    return TRUE;
}

}  // namespace

namespace {

struct Listing {
    QStringList* lines = nullptr;
    QString indent;
};

[[nodiscard]] QString describeWindow(HWND window) {
    std::array<wchar_t, 128> className{};
    GetClassNameW(window, className.data(), static_cast<int>(className.size()));

    std::array<wchar_t, 128> title{};
    GetWindowTextW(window, title.data(), static_cast<int>(title.size()));

    RECT rect{};
    GetWindowRect(window, &rect);

    return QStringLiteral("%1  \"%2\"  %3x%4 at %5,%6  %7")
        .arg(QString::fromWCharArray(className.data()))
        .arg(QString::fromWCharArray(title.data()))
        .arg(rect.right - rect.left)
        .arg(rect.bottom - rect.top)
        .arg(rect.left)
        .arg(rect.top)
        .arg(IsWindowVisible(window) != FALSE ? QStringLiteral("visible")
                                              : QStringLiteral("hidden"));
}

BOOL CALLBACK listChild(HWND window, LPARAM parameter) {
    auto* listing = reinterpret_cast<Listing*>(parameter);
    listing->lines->append(listing->indent + describeWindow(window));

    // One level down is enough to see where the icons live, and keeps the
    // listing short enough to paste into a report.
    Listing deeper{listing->lines, listing->indent + QStringLiteral("    ")};
    EnumChildWindows(window, &listChild, reinterpret_cast<LPARAM>(&deeper));
    return TRUE;
}

BOOL CALLBACK listTopLevelWorkers(HWND window, LPARAM parameter) {
    auto* lines = reinterpret_cast<QStringList*>(parameter);

    std::array<wchar_t, 64> className{};
    GetClassNameW(window, className.data(), static_cast<int>(className.size()));
    const QString name = QString::fromWCharArray(className.data());

    if (name == QStringLiteral("WorkerW") || name == QStringLiteral("Progman")) {
        lines->append(QStringLiteral("  ") + describeWindow(window));

        Listing listing{lines, QStringLiteral("      ")};
        EnumChildWindows(window, &listChild, reinterpret_cast<LPARAM>(&listing));
    }

    return TRUE;
}

}  // namespace

QString describeDesktopHierarchy() {
    QStringList lines;

    HWND progman = FindWindowW(kProgmanClass, nullptr);
    if (progman != nullptr) {
        requestDesktopSplit(progman);
    }

    lines.append(QStringLiteral("shell windows, one level of children each:"));
    EnumWindows(&listTopLevelWorkers, reinterpret_cast<LPARAM>(&lines));
    return lines.join(QLatin1Char('\n'));
}

QString describeLayout(DesktopLayout layout) {
    switch (layout) {
    case DesktopLayout::WorkerInsideProgman:
        return QStringLiteral("worker window inside Progman (newer Windows 11)");
    case DesktopLayout::SeparateWorkerWindow:
        return QStringLiteral("separate worker window");
    case DesktopLayout::ProgmanFallback:
        return QStringLiteral("Progman directly, no worker window");
    case DesktopLayout::Unknown:
        break;
    }
    return QStringLiteral("not recognised");
}

DesktopHost findDesktopHost() {
    HWND progman = FindWindowW(kProgmanClass, nullptr);
    if (progman == nullptr) {
        qCWarning(logDesktop) << "the desktop window was not found";
        return {};
    }

    requestDesktopSplit(progman);

    // Newest arrangement first, as the brief asks. On recent Windows 11
    // everything is inside Progman: the icons, and behind them a worker
    // window that draws the wallpaper. Children are returned top of the
    // z-order first, so the icons come back before that worker window, and
    // moving into it is moving behind them.
    const bool progmanHostsIcons = findChildByClass(progman, kIconHostClass) != nullptr;
    if (progmanHostsIcons) {
        if (HWND workerInsideProgman = findChildByClass(progman, kWorkerClass)) {
            qCInfo(logDesktop) << "desktop layout:"
                               << describeLayout(DesktopLayout::WorkerInsideProgman);
            return {DesktopLayout::WorkerInsideProgman, workerInsideProgman};
        }
    }

    // The long-standing arrangement: two worker windows side by side at the
    // top level, the second of which draws the wallpaper.
    WorkerSearch search;
    EnumWindows(enumerateTopLevel, reinterpret_cast<LPARAM>(&search));
    if (search.wallpaperHolder != nullptr) {
        qCInfo(logDesktop) << "desktop layout:"
                           << describeLayout(DesktopLayout::SeparateWorkerWindow);
        return {DesktopLayout::SeparateWorkerWindow, search.wallpaperHolder};
    }

    // Recognisable but incomplete. Progman is still a window we can live in,
    // and a wallpaper over the icons is better than nothing on screen.
    if (progmanHostsIcons) {
        qCWarning(logDesktop) << "no worker window appeared; using Progman itself,"
                              << "which may draw the lyrics over the icons";
        return {DesktopLayout::ProgmanFallback, progman};
    }

    qCWarning(logDesktop) << "the desktop is laid out in a way this build does not recognise";
    return {};
}

}  // namespace lw::platform
