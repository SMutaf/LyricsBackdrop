#include "artwork/resample.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace lw::artwork {
namespace {

// For each pixel along a line of the new size, where in the old line it reads
// from and how much of each pixel there.
struct Reads {
    std::size_t reach = 0;
    std::vector<int> first;
    std::vector<float> shares;
};

[[nodiscard]] double share(double distance, Reading reading) {
    distance = std::abs(distance);
    if (reading == Reading::Average) {
        return distance < 0.5 ? 1.0 : 0.0;
    }
    constexpr double kA = -0.75;
    if (distance < 1.0) {
        return ((kA + 2.0) * distance - (kA + 3.0)) * distance * distance + 1.0;
    }
    if (distance < 2.0) {
        return ((distance - 5.0) * distance + 8.0) * distance * kA - 4.0 * kA;
    }
    return 0.0;
}

[[nodiscard]] Reads readsFor(int from, int to, Reading reading) {
    const double scale = static_cast<double>(from) / to;
    const double wide = std::max(1.0, scale);
    const double half = (reading == Reading::Average ? 0.5 : 2.0) * wide;

    Reads reads;
    reads.reach = static_cast<std::size_t>(std::ceil(half * 2.0)) + 1;
    reads.first.resize(static_cast<std::size_t>(to));
    reads.shares.resize(static_cast<std::size_t>(to) * reads.reach);

    for (int i = 0; i < to; ++i) {
        const double middle = (i + 0.5) * scale - 0.5;
        const int first = static_cast<int>(std::floor(middle - half)) + 1;
        float* const shares = reads.shares.data() + static_cast<std::size_t>(i) * reads.reach;

        double whole = 0.0;
        for (std::size_t k = 0; k < reads.reach; ++k) {
            whole += share((first + static_cast<int>(k) - middle) / wide, reading);
        }
        for (std::size_t k = 0; k < reads.reach; ++k) {
            const double part = share((first + static_cast<int>(k) - middle) / wide, reading);
            // Between two pixels an average may fall on none: the nearest.
            shares[k] = whole > 0.0 ? static_cast<float>(part / whole) : (k == 0 ? 1.0F : 0.0F);
        }
        reads.first[static_cast<std::size_t>(i)] = first;
    }
    return reads;
}

}  // namespace

Colours resampled(const Colours& picture, int width, int height, Reading reading) {
    if (picture.isEmpty() || width <= 0 || height <= 0) {
        return {};
    }

    const auto oldWidth = static_cast<std::size_t>(picture.width);
    const auto newWidth = static_cast<std::size_t>(width);
    const auto newHeight = static_cast<std::size_t>(height);

    const Reads across = readsFor(picture.width, width, reading);
    std::vector<float> wide(newWidth * static_cast<std::size_t>(picture.height) * 3);
    for (std::size_t y = 0; y < static_cast<std::size_t>(picture.height); ++y) {
        const float* const row = picture.values.data() + y * oldWidth * 3;
        float* to = wide.data() + y * newWidth * 3;
        for (std::size_t x = 0; x < newWidth; ++x, to += 3) {
            const float* const shares = across.shares.data() + x * across.reach;
            float red = 0.0F;
            float green = 0.0F;
            float blue = 0.0F;
            for (std::size_t k = 0; k < across.reach; ++k) {
                const int at = std::clamp(across.first[x] + static_cast<int>(k), 0,
                                          picture.width - 1);
                const float* const pixel = row + static_cast<std::size_t>(at) * 3;
                red += pixel[0] * shares[k];
                green += pixel[1] * shares[k];
                blue += pixel[2] * shares[k];
            }
            to[0] = red;
            to[1] = green;
            to[2] = blue;
        }
    }

    const Reads down = readsFor(picture.height, height, reading);
    Colours result{width, height, std::vector<float>(newWidth * newHeight * 3, 0.0F)};
    for (std::size_t y = 0; y < newHeight; ++y) {
        float* const to = result.values.data() + y * newWidth * 3;
        for (std::size_t k = 0; k < down.reach; ++k) {
            const float part = down.shares[y * down.reach + k];
            const int at = std::clamp(down.first[y] + static_cast<int>(k), 0, picture.height - 1);
            const float* const row = wide.data() + static_cast<std::size_t>(at) * newWidth * 3;
            for (std::size_t i = 0; i < newWidth * 3; ++i) {
                to[i] += row[i] * part;
            }
        }
    }
    return result;
}

std::vector<float> blurred(const std::vector<float>& plane, int width, int height, float sigma) {
    const auto across = static_cast<std::size_t>(std::max(0, width));
    const auto down = static_cast<std::size_t>(std::max(0, height));
    if (plane.size() != across * down || plane.empty() || sigma <= 0.0F) {
        return plane;
    }

    const int reach = static_cast<int>(std::ceil(sigma * 3.0F));
    std::vector<float> bell(static_cast<std::size_t>(reach) * 2 + 1);
    float whole = 0.0F;
    for (int i = -reach; i <= reach; ++i) {
        const float at = static_cast<float>(i) / sigma;
        whole += bell[static_cast<std::size_t>(i + reach)] = std::exp(-0.5F * at * at);
    }
    for (float& part : bell) {
        part /= whole;
    }

    // Both ways a whole row at a time, which is what the compiler can do many
    // pixels of at once: along the row it is the row itself, moved.
    std::vector<float> once(plane.size(), 0.0F);
    std::vector<float> longer(across + static_cast<std::size_t>(reach) * 2);
    for (std::size_t y = 0; y < down; ++y) {
        const float* const row = plane.data() + y * across;
        std::fill_n(longer.begin(), reach, row[0]);
        std::copy_n(row, across, longer.begin() + reach);
        std::fill_n(longer.end() - reach, reach, row[across - 1]);

        float* const to = once.data() + y * across;
        for (std::size_t k = 0; k < bell.size(); ++k) {
            const float part = bell[k];
            const float* const from = longer.data() + k;
            for (std::size_t x = 0; x < across; ++x) {
                to[x] += from[x] * part;
            }
        }
    }

    std::vector<float> twice(plane.size(), 0.0F);
    for (std::size_t y = 0; y < down; ++y) {
        float* const to = twice.data() + y * across;
        for (int k = -reach; k <= reach; ++k) {
            const float part = bell[static_cast<std::size_t>(k + reach)];
            const int at = std::clamp(static_cast<int>(y) + k, 0, height - 1);
            const float* const from = once.data() + static_cast<std::size_t>(at) * across;
            for (std::size_t x = 0; x < across; ++x) {
                to[x] += from[x] * part;
            }
        }
    }
    return twice;
}

}  // namespace lw::artwork
