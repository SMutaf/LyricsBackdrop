#pragma once

namespace lw::artwork {

// One layer of the network: every pixel of the picture going in is so many
// channels, and every pixel coming out is a mix of the nine around it, by the
// weights, with a bias added and what is below zero made less by a slope.
//
// The channels coming out are always a multiple of this many, and the weights
// are kept in the order they are used in: for each block of that many
// channels out, for each of the nine places, for each channel in, the block.
inline constexpr int kBlock = 16;

struct Convolution {
    int in = 0;
    int out = 0;
    const float* weights = nullptr;
    const float* bias = nullptr;
    const float* slopes = nullptr;
};

// Works out the rows from first to end, not end itself. Both pictures have a
// border one pixel wide all round, which is nothing, so that the pixels at the
// edge have nine around them like the rest; width and the rows leave it out.
using ConvolveRows = void (*)(const Convolution& layer,
                              const float* source,
                              float* target,
                              int width,
                              int first,
                              int end);

// For any processor.
void convolveRowsPlain(const Convolution& layer,
                       const float* source,
                       float* target,
                       int width,
                       int first,
                       int end);

// For one with AVX2 and FMA; several times as fast. Not to be called on
// another: ask fastestConvolution for the one to use here.
void convolveRowsAvx2(const Convolution& layer,
                      const float* source,
                      float* target,
                      int width,
                      int first,
                      int end);

[[nodiscard]] ConvolveRows fastestConvolution();

}  // namespace lw::artwork
