#pragma once

#include <QImage>
#include <QSize>

#include <atomic>

namespace lw::artwork {

// Whether a cover of this size gains from being made larger. One that is
// large already does not, and one so small that it is an icon has nothing in
// it to make a large picture from.
[[nodiscard]] bool isWorthEnlarging(QSize size);

// The cover large enough to fill a screen with: about twelve hundred pixels
// for the three hundred that players hand over. Null when it is not worth it,
// when the network is not there, or when stop became true on the way.
//
// Takes about a second of a few processors, so it is for a thread of its own.
[[nodiscard]] QImage enlargedCover(const QImage& cover,
                                   int threads,
                                   const std::atomic<bool>& stop);

}  // namespace lw::artwork
