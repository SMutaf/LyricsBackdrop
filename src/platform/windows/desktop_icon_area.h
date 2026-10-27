#pragma once

#include <QMargins>
#include <QRect>

namespace lw::platform {

// How much of the desktop the icons are using.
//
// The lyrics sit underneath the icons, which keeps the icons clickable but
// does not keep them readable: words behind a column of file names are a mess
// for both. So the room the icons occupy is measured and the lyrics are laid
// out as though the screen did not extend that far.
//
// Windows offers no call for this. What it does offer is the icon view itself,
// which will say how many icons it is showing, and the icon cell size, which
// the user chooses in their display settings. Between them the number of
// columns follows. It is exact for the usual arrangement, icons auto-arranged
// from one edge, and an estimate for icons dropped anywhere the user liked.

struct IconArea {
    // False when there was nothing to ask: no icon view, or icons on another
    // screen than the one in question.
    bool measured = false;

    int columns = 0;
    int columnWidthPx = 0;

    // How far in from the left of the screen the icons reach, including
    // whatever the icon view itself is offset by.
    int leftPx = 0;

    [[nodiscard]] QMargins margins() const {
        return measured ? QMargins(leftPx, 0, 0, 0) : QMargins{};
    }
};

// How many columns a number of icons fills, given how many fit in one.
//
// Separated out because it is the part that can be got wrong, and the only
// part that can be tested on a machine with no desktop.
[[nodiscard]] int iconColumnsFor(int iconCount, int rowsPerColumn);

// Measures the icons on the screen the given rectangle covers.
[[nodiscard]] IconArea measureDesktopIconArea(const QRect& screenPx);

// Where the icon view itself is, in pixels of the screen. Empty when there
// is none to find.
//
// The shell gives an icon's position in the view's own coordinates, so
// anything drawing them somewhere else needs to know where the view starts.
[[nodiscard]] QRect desktopIconViewRect();

}  // namespace lw::platform
