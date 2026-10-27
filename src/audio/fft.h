#pragma once

#include <QList>

#include <vector>

namespace lw::audio {

// The transform that turns a block of sound into a spectrum.
//
// Written out here rather than taken from a library: it is forty lines of
// arithmetic with no dependencies, it is the one piece of this whose output
// a test can state exactly, and a library would have to be found, built and
// shipped on two platforms for the same result.
//
// Radix two, so a block is a power of two long. Everything in this module
// works in blocks of that size and nothing else has to know why.

// True for 1, 2, 4, 8 and so on. A block of any other length is not a block
// this can transform.
[[nodiscard]] bool isPowerOfTwo(int size);

// The magnitude of each frequency, for a block of samples.
//
// The block is windowed first, because a block of sound cut out of a longer
// sound has edges the sound itself does not, and those edges are heard by
// the transform as frequencies that are not there.
//
// The result is half the block long: the upper half of a transform of real
// samples is the mirror of the lower, and says nothing new. Empty for a
// block that is not a power of two long.
[[nodiscard]] std::vector<float> magnitudeSpectrum(const std::vector<float>& block);

// The window applied above, for a test that wants to see it on its own.
[[nodiscard]] std::vector<float> hannWindow(int size);

// Which frequency a place in the spectrum stands for.
[[nodiscard]] double frequencyOfBin(int bin, int blockSize, int sampleRate);

// The nearest place in the spectrum to a frequency, clamped to the spectrum.
[[nodiscard]] int binOfFrequency(double frequency, int blockSize, int sampleRate);

}  // namespace lw::audio
