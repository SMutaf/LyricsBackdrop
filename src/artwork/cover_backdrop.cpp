#include "artwork/cover_backdrop.h"

#include <QColor>
#include <QRandomGenerator>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace lw::artwork {
namespace {

// Worked out this small, and made as large as asked for afterwards: there is
// nothing in it that a small picture could not hold.
constexpr int kSmall = 96;

// How far each pixel is spread to either side, and how many times over. Three
// times is as good as a true blur to the eye.
constexpr int kReach = 15;
constexpr int kTimes = 3;

using Pixel = std::array<float, 3>;

// Every pixel the middle of those within reach of it along a row or a column,
// the edge's own standing in for those past it.
void spread(std::vector<Pixel>& pixels, int step, int across) {
    std::vector<Pixel> line(kSmall);
    for (int row = 0; row < kSmall; ++row) {
        const auto at = [&](int i) -> Pixel& {
            return pixels[static_cast<std::size_t>(row * across + std::clamp(i, 0, kSmall - 1) * step)];
        };
        for (int i = 0; i < kSmall; ++i) {
            Pixel sum{};
            for (int by = -kReach; by <= kReach; ++by) {
                const Pixel& near = at(i + by);
                for (std::size_t c = 0; c < 3; ++c) {
                    sum[c] += near[c];
                }
            }
            for (std::size_t c = 0; c < 3; ++c) {
                line[static_cast<std::size_t>(i)][c] = sum[c] / (2 * kReach + 1);
            }
        }
        for (int i = 0; i < kSmall; ++i) {
            at(i) = line[static_cast<std::size_t>(i)];
        }
    }
}

}  // namespace

QImage coverBackdrop(const QImage& cover, int side) {
    if (cover.isNull() || side <= 0) {
        return {};
    }

    const QImage small = cover.scaled(kSmall, kSmall, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                             .convertToFormat(QImage::Format_RGB32);
    std::vector<Pixel> pixels(static_cast<std::size_t>(kSmall * kSmall));
    for (int y = 0; y < kSmall; ++y) {
        for (int x = 0; x < kSmall; ++x) {
            const QRgb seen = small.pixel(x, y);
            pixels[static_cast<std::size_t>(y * kSmall + x)] = {static_cast<float>(qRed(seen)),
                                                                static_cast<float>(qGreen(seen)),
                                                                static_cast<float>(qBlue(seen))};
        }
    }
    for (int i = 0; i < kTimes; ++i) {
        spread(pixels, 1, kSmall);
        spread(pixels, kSmall, 1);
    }

    // Mixed together colours lose some of their strength, which is given
    // back; and all of it is brought to where a card of any lightness can be
    // told from it.
    for (Pixel& pixel : pixels) {
        const float grey = 0.299F * pixel[0] + 0.587F * pixel[1] + 0.114F * pixel[2];
        const float dark = 0.34F + 0.24F * (1.0F - grey / 255.0F);
        for (float& c : pixel) {
            c = std::clamp((grey + (c - grey) * 1.45F) * dark, 0.0F, 255.0F);
        }
    }

    // Made large between the pixels, and with less than one step of noise:
    // without it the slow change from one dark colour to the next is seen as
    // bands.
    QImage large(side, side, QImage::Format_RGB32);
    QRandomGenerator noise(1);
    const float scale = static_cast<float>(kSmall - 1) / static_cast<float>(std::max(1, side - 1));
    for (int y = 0; y < side; ++y) {
        const float v = static_cast<float>(y) * scale;
        const int top = std::min(static_cast<int>(v), kSmall - 2);
        const float down = v - static_cast<float>(top);
        auto* line = reinterpret_cast<QRgb*>(large.scanLine(y));
        for (int x = 0; x < side; ++x) {
            const float u = static_cast<float>(x) * scale;
            const int left = std::min(static_cast<int>(u), kSmall - 2);
            const float along = u - static_cast<float>(left);
            const auto here = static_cast<std::size_t>(top * kSmall + left);
            const float grain = static_cast<float>(noise.generateDouble());
            std::array<int, 3> out{};
            for (std::size_t c = 0; c < 3; ++c) {
                const float above = pixels[here][c] * (1 - along) + pixels[here + 1][c] * along;
                const float below =
                    pixels[here + kSmall][c] * (1 - along) + pixels[here + kSmall + 1][c] * along;
                out[c] = std::clamp(static_cast<int>(above * (1 - down) + below * down + grain), 0, 255);
            }
            line[x] = qRgb(out[0], out[1], out[2]);
        }
    }
    return large;
}

}  // namespace lw::artwork
