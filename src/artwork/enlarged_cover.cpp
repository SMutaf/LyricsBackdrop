#include "artwork/enlarged_cover.h"

#include "artwork/cover_network.h"
#include "artwork/resample.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <random>
#include <vector>

namespace lw::artwork {
namespace {

// A cover this large is shown as it is.
constexpr int kLargeEnough = 900;

// The smallest worth it, by its shorter side.
constexpr int kTooSmall = 80;

// The most the network is given. The work grows with the pixels, and so does
// the memory; what a larger cover has beyond this is put back afterwards.
constexpr int kMostForNetwork = 400;

// What most players hand over. A smaller cover is shown at more times its
// size, and its grain with it, which has to be the fainter for it.
constexpr float kUsualSide = 300.0F;

[[nodiscard]] Colours coloursOf(const QImage& picture) {
    const QImage rgb = picture.convertToFormat(QImage::Format_RGB888);
    Colours colours{rgb.width(), rgb.height(), {}};
    const auto across = static_cast<std::size_t>(rgb.width()) * 3;
    colours.values.reserve(across * static_cast<std::size_t>(rgb.height()));
    for (int y = 0; y < rgb.height(); ++y) {
        const uchar* const row = rgb.constScanLine(y);
        for (std::size_t x = 0; x < across; ++x) {
            colours.values.push_back(static_cast<float>(row[x]) / 255.0F);
        }
    }
    return colours;
}

[[nodiscard]] QImage pictureOf(const Colours& colours) {
    QImage picture(colours.width, colours.height, QImage::Format_RGB888);
    const auto across = static_cast<std::size_t>(colours.width) * 3;
    for (int y = 0; y < colours.height; ++y) {
        const float* const from = colours.values.data() + static_cast<std::size_t>(y) * across;
        uchar* const row = picture.scanLine(y);
        for (std::size_t x = 0; x < across; ++x) {
            row[x] = static_cast<uchar>(std::clamp(from[x], 0.0F, 1.0F) * 255.0F + 0.5F);
        }
    }
    return picture;
}

[[nodiscard]] std::vector<float> greyOf(const Colours& colours) {
    std::vector<float> grey(colours.values.size() / 3);
    for (std::size_t i = 0; i < grey.size(); ++i) {
        const float* const pixel = colours.values.data() + i * 3;
        grey[i] = std::clamp(pixel[0] * 0.299F + pixel[1] * 0.587F + pixel[2] * 0.114F, 0.0F, 1.0F);
    }
    return grey;
}

// How far every pixel is from what is around it.
[[nodiscard]] std::vector<float> detailOf(const std::vector<float>& grey,
                                          int width,
                                          int height,
                                          float sigma) {
    std::vector<float> detail = blurred(grey, width, height, sigma);
    for (std::size_t i = 0; i < detail.size(); ++i) {
        detail[i] = std::abs(grey[i] - detail[i]);
    }
    return detail;
}

// The network guesses, and its guess made small again should be the cover it
// was given. What it is off by is added back, which keeps the cover's own
// colours, thins the strokes the network draws too thick, and brings back
// what a cover had beyond the size the network was given it at.
void bringBack(Colours& large, const Colours& cover) {
    Colours off = resampled(large, cover.width, cover.height, Reading::Average);
    for (std::size_t i = 0; i < off.values.size(); ++i) {
        off.values[i] = cover.values[i] - off.values[i];
    }
    const Colours add = resampled(off, large.width, large.height, Reading::Cubic);
    for (std::size_t i = 0; i < large.values.size(); ++i) {
        large.values[i] = std::clamp(large.values[i] + add.values[i], 0.0F, 1.0F);
    }
}

// How grainy a cover is. Half of it has less detail than the middle one, and
// a quarter less than the one at the quarter; if all of it were grain both
// would say the same. Where they differ something is drawn there, which is
// not grain however fine it is, and the lower of the two is nearer.
[[nodiscard]] float grainOf(const Colours& cover) {
    std::vector<float> detail = detailOf(greyOf(cover), cover.width, cover.height, 1.0F);
    const auto at = [&](std::size_t part) {
        const auto place = detail.begin() + static_cast<std::ptrdiff_t>(detail.size() / part);
        std::nth_element(detail.begin(), place, detail.end());
        return *place;
    };
    const float grain = std::min({at(2) * 3.2F, at(4) * 6.8F, 7.0F / 255.0F});
    const auto longest = static_cast<float>(std::max(cover.width, cover.height));
    return grain * std::min(longest / kUsualSide, 1.0F);
}

// Where a picture is calm the network takes the texture for noise and wipes
// it, and skin comes out like plastic. There some of the cover itself is laid
// over it, and grain, as much as the cover has.
void giveTexture(Colours& large, const Colours& cover) {
    const float grain = grainOf(cover);
    const std::vector<float> grey = greyOf(large);
    const std::vector<float> detail =
        blurred(detailOf(grey, large.width, large.height, 3.0F), large.width, large.height, 4.0F);
    const Colours smooth = resampled(cover, large.width, large.height, Reading::Cubic);

    // The same grain every time, so that a cover is always the same picture.
    std::mt19937 dice(1912);
    std::vector<float> noise(grey.size());
    for (float& speck : noise) {
        // Three throws added up are near enough to a bell.
        float sum = -1.5F;
        for (int i = 0; i < 3; ++i) {
            sum += static_cast<float>(dice() >> 8) / 16777216.0F;
        }
        speck = sum;
    }
    noise = blurred(noise, large.width, large.height, 0.75F);
    double power = 0.0;
    for (const float speck : noise) {
        power += static_cast<double>(speck) * speck;
    }
    const float even =
        power > 0.0 ? static_cast<float>(1.0 / std::sqrt(power / static_cast<double>(noise.size())))
                    : 0.0F;

    for (std::size_t i = 0; i < grey.size(); ++i) {
        const float calm = 0.45F * std::exp(-detail[i] * 51.0F);
        const float speck = noise[i] * even * grain * std::min(grey[i] * 4.25F, 1.0F);
        for (std::size_t colour = 0; colour < 3; ++colour) {
            float& value = large.values[i * 3 + colour];
            value += (smooth.values[i * 3 + colour] - value) * calm + speck;
        }
    }
}

}  // namespace

bool isWorthEnlarging(QSize size) {
    return std::min(size.width(), size.height()) >= kTooSmall &&
           std::max(size.width(), size.height()) < kLargeEnough;
}

QImage enlargedCover(const QImage& cover, int threads, const std::atomic<bool>& stop) {
    if (cover.isNull() || !isWorthEnlarging(cover.size())) {
        return {};
    }

    const Colours whole = coloursOf(cover);
    const int longest = std::max(whole.width, whole.height);
    const bool shrink = longest > kMostForNetwork;
    const auto fitted = [&](int side) {
        return std::max(1, static_cast<int>(std::lround(static_cast<double>(side) *
                                                        kMostForNetwork / longest)));
    };
    Colours large = CoverNetwork::carried().enlarged(
        shrink ? resampled(whole, fitted(whole.width), fitted(whole.height), Reading::Cubic) : whole,
        threads, stop);
    if (large.isEmpty() || stop) {
        return {};
    }

    bringBack(large, whole);
    if (stop) {
        return {};
    }
    giveTexture(large, whole);
    return pictureOf(large);
}

}  // namespace lw::artwork
