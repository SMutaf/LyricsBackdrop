#pragma once

#include <QIcon>
#include <QImage>
#include <QList>
#include <QRect>

namespace lw::app {

// The application's mark: three lines of a song, each of its own length as
// lines are, each further on than the one before it and darker, the one being
// sung the last and black.
//
// Drawn rather than shrunk from one large picture. At the size of the tray a
// line is two pixels high, and a picture made smaller would leave every edge
// between two pixels; here each size has its lines on whole pixels, the same
// gap between them, and as much room on the left as on the right and above as
// below. Only their round ends are smoothed.

// Where the three lines are in a picture this many pixels wide, the top one
// first; their ends are half circles. An even number of pixels, or there is no
// middle to be in.
[[nodiscard]] QList<QRect> appIconLines(int size);

// On a light plate with round corners: the black line would not be seen on a
// dark taskbar without it.
[[nodiscard]] QImage drawnAppIcon(int size);

// Every size a window, the taskbar and the tray ask for.
[[nodiscard]] QList<int> appIconSizes();
[[nodiscard]] QIcon appIcon();

}  // namespace lw::app
