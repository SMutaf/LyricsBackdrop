#pragma once

#include <QString>

// Forward declared rather than including windows.h, which would reach every
// file that includes this one.
struct HWND__;
using HWND = HWND__*;

namespace lw::platform {

// Finding the window to sit inside, between the wallpaper and the desktop
// icons.
//
// Windows offers no supported way to do this. What exists is a sequence that
// the shell has honoured for years: a private message asks Explorer to split
// the desktop into a window holding the wallpaper and another holding the
// icons, after which a window parented into the first draws underneath the
// icons while they stay on top and clickable.
//
// The arrangement is not stable between Windows versions, and changed again
// during Windows 11. Everything that knows about it is in this one file, so
// the next change is a change here and nowhere else.

// Which arrangement was found. Reported so that a machine where this goes
// wrong can say which path it took, which is the first thing worth knowing.
enum class DesktopLayout {
    // Nothing recognisable was found. Attaching is not possible.
    Unknown,

    // Newer Windows 11: Progman holds both the icons and, behind them, a
    // worker window that draws the wallpaper.
    WorkerInsideProgman,

    // The long-standing arrangement: Explorer makes a second top level
    // worker window to hold the wallpaper, as a sibling of the one that
    // holds the icons.
    SeparateWorkerWindow,

    // Recognisable but incomplete: the worker window never appeared, so
    // Progman is used directly. Lyrics may end up over the icons rather than
    // under them.
    ProgmanFallback,
};

[[nodiscard]] QString describeLayout(DesktopLayout layout);

struct DesktopHost {
    DesktopLayout layout = DesktopLayout::Unknown;

    // The window to become a child of. Null when nothing was found.
    HWND host = nullptr;

    [[nodiscard]] bool isValid() const {
        return host != nullptr && layout != DesktopLayout::Unknown;
    }
};

// Asks Explorer to split the desktop, then finds the window to attach to.
//
// Safe to call repeatedly: asking twice costs a message and changes nothing,
// which is what makes recovering from an Explorer restart a matter of calling
// it again.
[[nodiscard]] DesktopHost findDesktopHost();

// The shell's windows as they actually are on this machine, as lines of text.
//
// When attaching goes wrong on a build nobody here has, this is what says
// why: the arrangement is printed and compared against what findDesktopHost
// looks for.
[[nodiscard]] QString describeDesktopHierarchy();

}  // namespace lw::platform
