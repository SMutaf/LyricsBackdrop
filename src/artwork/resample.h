#pragma once

#include "artwork/cover_network.h"

#include <vector>

namespace lw::artwork {

// How a picture is read between its pixels when its size changes. An average
// is what making one smaller wants: every pixel counts once. A cubic curve is
// what making one larger wants: it runs smoothly through the pixels there are.
enum class Reading {
    Average,
    Cubic,
};

// The same picture at another size, as numbers: nothing is rounded or cut off.
[[nodiscard]] Colours resampled(const Colours& picture, int width, int height, Reading reading);

// One number to a pixel, blurred by a bell this many pixels wide.
[[nodiscard]] std::vector<float> blurred(const std::vector<float>& plane,
                                         int width,
                                         int height,
                                         float sigma);

}  // namespace lw::artwork
