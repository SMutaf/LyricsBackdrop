#include "audio/fft.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

namespace lw::audio {
namespace {

// In place, decimation in time. The block arrives in bit-reversed order and
// leaves in frequency order.
void transform(std::vector<std::complex<float>>& block) {
    const std::size_t size = block.size();

    for (std::size_t index = 1, reversed = 0; index < size; ++index) {
        std::size_t bit = size >> 1;
        for (; (reversed & bit) != 0; bit >>= 1) {
            reversed ^= bit;
        }
        reversed ^= bit;

        if (index < reversed) {
            std::swap(block[index], block[reversed]);
        }
    }

    for (std::size_t length = 2; length <= size; length <<= 1) {
        const double angle = -2.0 * std::numbers::pi / static_cast<double>(length);
        const std::complex<float> step(static_cast<float>(std::cos(angle)),
                                       static_cast<float>(std::sin(angle)));

        for (std::size_t start = 0; start < size; start += length) {
            std::complex<float> turn(1.0F, 0.0F);

            for (std::size_t offset = 0; offset < length / 2; ++offset) {
                const std::complex<float> even = block[start + offset];
                const std::complex<float> odd = block[start + offset + length / 2] * turn;

                block[start + offset] = even + odd;
                block[start + offset + length / 2] = even - odd;

                turn *= step;
            }
        }
    }
}

}  // namespace

bool isPowerOfTwo(int size) {
    return size > 0 && (size & (size - 1)) == 0;
}

std::vector<float> hannWindow(int size) {
    std::vector<float> window;
    if (size <= 0) {
        return window;
    }

    window.resize(static_cast<std::size_t>(size));
    for (int index = 0; index < size; ++index) {
        const double phase = 2.0 * std::numbers::pi * index / (size - 1);
        window[static_cast<std::size_t>(index)] = static_cast<float>(0.5 * (1.0 - std::cos(phase)));
    }

    return window;
}

std::vector<float> magnitudeSpectrum(const std::vector<float>& block) {
    const int size = static_cast<int>(block.size());
    if (!isPowerOfTwo(size) || size < 2) {
        return {};
    }

    const std::vector<float> window = hannWindow(size);

    std::vector<std::complex<float>> working(block.size());
    for (std::size_t index = 0; index < block.size(); ++index) {
        working[index] = std::complex<float>(block[index] * window[index], 0.0F);
    }

    transform(working);

    // Half the block, and scaled by it: a sine of amplitude one comes back
    // as about one however long the block is, which is what lets a level
    // mean the same thing at any block size.
    const std::size_t half = working.size() / 2;
    const float scale = 4.0F / static_cast<float>(size);

    std::vector<float> magnitudes(half);
    for (std::size_t index = 0; index < half; ++index) {
        magnitudes[index] = std::abs(working[index]) * scale;
    }

    return magnitudes;
}

double frequencyOfBin(int bin, int blockSize, int sampleRate) {
    if (blockSize <= 0 || sampleRate <= 0) {
        return 0.0;
    }

    return static_cast<double>(bin) * sampleRate / blockSize;
}

int binOfFrequency(double frequency, int blockSize, int sampleRate) {
    if (blockSize <= 0 || sampleRate <= 0) {
        return 0;
    }

    const int bin = static_cast<int>(std::lround(frequency * blockSize / sampleRate));
    return std::clamp(bin, 0, blockSize / 2 - 1);
}

}  // namespace lw::audio
