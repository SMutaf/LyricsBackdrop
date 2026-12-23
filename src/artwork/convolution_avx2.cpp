// Built with AVX2 on, unlike everything else, so nothing may be included here
// that has code of its own: the linker keeps one copy of an inline function,
// and it could be the one from this file, which an older processor cannot run.
#include "artwork/convolution.h"

#include <cstddef>
#include <immintrin.h>

namespace lw::artwork {
namespace {

// What is below zero, made less by its slope.
inline __m256 bent(__m256 sum, const float* slopes) {
    const __m256 zero = _mm256_setzero_ps();
    return _mm256_fmadd_ps(_mm256_min_ps(sum, zero), _mm256_loadu_ps(slopes),
                           _mm256_max_ps(sum, zero));
}

// One block of the channels out, for six pixels side by side: twelve sums,
// two of weights and one value, which is what sixteen registers hold. Written
// out rather than in a loop because the compiler does not keep an array of
// them in registers, and that is the whole of the speed.
inline void sixPixels(const float* around,
                      std::ptrdiff_t sourceRow,
                      std::ptrdiff_t in,
                      const float* weights,
                      const float* bias,
                      const float* slopes,
                      float* target,
                      std::ptrdiff_t out) {
    __m256 a0 = _mm256_loadu_ps(bias);
    __m256 b0 = _mm256_loadu_ps(bias + 8);
    __m256 a1 = a0, a2 = a0, a3 = a0, a4 = a0, a5 = a0;
    __m256 b1 = b0, b2 = b0, b3 = b0, b4 = b0, b5 = b0;

    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            const float* from = around + row * sourceRow + column * in;
            for (std::ptrdiff_t channel = 0; channel < in; ++channel) {
                const __m256 a = _mm256_loadu_ps(weights);
                const __m256 b = _mm256_loadu_ps(weights + 8);
                weights += kBlock;

                __m256 value = _mm256_broadcast_ss(from);
                a0 = _mm256_fmadd_ps(value, a, a0);
                b0 = _mm256_fmadd_ps(value, b, b0);
                value = _mm256_broadcast_ss(from + in);
                a1 = _mm256_fmadd_ps(value, a, a1);
                b1 = _mm256_fmadd_ps(value, b, b1);
                value = _mm256_broadcast_ss(from + 2 * in);
                a2 = _mm256_fmadd_ps(value, a, a2);
                b2 = _mm256_fmadd_ps(value, b, b2);
                value = _mm256_broadcast_ss(from + 3 * in);
                a3 = _mm256_fmadd_ps(value, a, a3);
                b3 = _mm256_fmadd_ps(value, b, b3);
                value = _mm256_broadcast_ss(from + 4 * in);
                a4 = _mm256_fmadd_ps(value, a, a4);
                b4 = _mm256_fmadd_ps(value, b, b4);
                value = _mm256_broadcast_ss(from + 5 * in);
                a5 = _mm256_fmadd_ps(value, a, a5);
                b5 = _mm256_fmadd_ps(value, b, b5);
                ++from;
            }
        }
    }

    const auto put = [slopes](float* pixel, __m256 a, __m256 b) {
        _mm256_storeu_ps(pixel, bent(a, slopes));
        _mm256_storeu_ps(pixel + 8, bent(b, slopes + 8));
    };
    put(target, a0, b0);
    put(target + out, a1, b1);
    put(target + 2 * out, a2, b2);
    put(target + 3 * out, a3, b3);
    put(target + 4 * out, a4, b4);
    put(target + 5 * out, a5, b5);
}

// The same for one pixel, for the few left at the end of a row.
inline void onePixel(const float* around,
                     std::ptrdiff_t sourceRow,
                     std::ptrdiff_t in,
                     const float* weights,
                     const float* bias,
                     const float* slopes,
                     float* target) {
    __m256 a = _mm256_loadu_ps(bias);
    __m256 b = _mm256_loadu_ps(bias + 8);
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            const float* const from = around + row * sourceRow + column * in;
            for (std::ptrdiff_t channel = 0; channel < in; ++channel) {
                const __m256 value = _mm256_broadcast_ss(from + channel);
                a = _mm256_fmadd_ps(value, _mm256_loadu_ps(weights), a);
                b = _mm256_fmadd_ps(value, _mm256_loadu_ps(weights + 8), b);
                weights += kBlock;
            }
        }
    }
    _mm256_storeu_ps(target, bent(a, slopes));
    _mm256_storeu_ps(target + 8, bent(b, slopes + 8));
}

}  // namespace

void convolveRowsAvx2(const Convolution& layer,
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
        const float* const around = source + y * sourceRow;
        float* const row = target + (y + 1) * targetRow + out;

        // A block at a time along the whole row, so that the weights of one
        // block stay close by while they are used.
        for (std::ptrdiff_t block = 0; block < out; block += kBlock) {
            const float* const weights = layer.weights + block * 9 * in;
            const float* const bias = layer.bias + block;
            const float* const slopes = layer.slopes + block;

            int x = 0;
            for (; x + 6 <= width; x += 6) {
                sixPixels(around + x * in, sourceRow, in, weights, bias, slopes,
                          row + x * out + block, out);
            }
            for (; x < width; ++x) {
                onePixel(around + x * in, sourceRow, in, weights, bias, slopes,
                         row + x * out + block);
            }
        }
    }
    _mm256_zeroupper();
}

}  // namespace lw::artwork
