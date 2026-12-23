#include "artwork/convolution.h"

#include <cstddef>

#if defined(LW_HAS_AVX2_BUILD) && defined(_MSC_VER)
#include <intrin.h>
#endif

namespace lw::artwork {
namespace {

[[nodiscard]] bool hasAvx2() {
#if !defined(LW_HAS_AVX2_BUILD)
    return false;
#elif defined(_MSC_VER)
    int about[4] = {};
    __cpuid(about, 0);
    if (about[0] < 7) {
        return false;
    }

    // The processor having it is not enough: the system has to be one that
    // keeps the wide registers when it changes from one program to another.
    constexpr int kFma = 1 << 12;
    constexpr int kSystemSaves = 1 << 27;
    __cpuid(about, 1);
    if ((about[2] & kFma) == 0 || (about[2] & kSystemSaves) == 0 || (_xgetbv(0) & 6) != 6) {
        return false;
    }

    constexpr int kAvx2 = 1 << 5;
    __cpuidex(about, 7, 0);
    return (about[1] & kAvx2) != 0;
#else
    return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
#endif
}

}  // namespace

ConvolveRows fastestConvolution() {
#if defined(LW_HAS_AVX2_BUILD)
    static const bool fast = hasAvx2();
    if (fast) {
        return &convolveRowsAvx2;
    }
#endif
    return &convolveRowsPlain;
}

void convolveRowsPlain(const Convolution& layer,
                       const float* source,
                       float* target,
                       int width,
                       int first,
                       int end) {
    const std::ptrdiff_t in = layer.in;
    const std::ptrdiff_t out = layer.out;
    const std::ptrdiff_t sourceRow = (width + 2) * in;
    const std::ptrdiff_t targetRow = (width + 2) * out;

    for (int y = first; y < end; ++y) {
        for (int x = 0; x < width; ++x) {
            const float* const around = source + y * sourceRow + x * in;
            float* const pixel = target + (y + 1) * targetRow + (x + 1) * out;
            const float* weights = layer.weights;

            for (std::ptrdiff_t block = 0; block < out; block += kBlock) {
                float sum[kBlock];
                for (int i = 0; i < kBlock; ++i) {
                    sum[i] = layer.bias[block + i];
                }

                for (int row = 0; row < 3; ++row) {
                    for (int column = 0; column < 3; ++column) {
                        const float* const from = around + row * sourceRow + column * in;
                        for (std::ptrdiff_t channel = 0; channel < in; ++channel) {
                            const float value = from[channel];
                            for (int i = 0; i < kBlock; ++i) {
                                sum[i] += value * weights[i];
                            }
                            weights += kBlock;
                        }
                    }
                }

                for (int i = 0; i < kBlock; ++i) {
                    const float slope = sum[i] < 0.0F ? layer.slopes[block + i] : 1.0F;
                    pixel[block + i] = sum[i] * slope;
                }
            }
        }
    }
}

}  // namespace lw::artwork
