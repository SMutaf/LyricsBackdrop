#pragma once

#include "artwork/convolution.h"

#include <QByteArray>

#include <atomic>
#include <cstddef>
#include <vector>

namespace lw::artwork {

// Colours as numbers from 0 to 1, red, green and blue by turns, row by row.
struct Colours {
    int width = 0;
    int height = 0;
    std::vector<float> values;

    [[nodiscard]] bool isEmpty() const {
        return width <= 0 || height <= 0;
    }
};

// A network that has learnt what a picture four times the size looks like:
// Real-ESRGAN's realesr-general-x4v3, thirty-four layers of the same simple
// kind. It is run here, on the processor, rather than through a library that
// can run any network, which is a lot to carry for one this simple.
class CoverNetwork {
public:
    static constexpr int kTimes = 4;

    // The one the application carries.
    [[nodiscard]] static const CoverNetwork& carried();

    // From the bytes tools/make_cover_network.py writes.
    explicit CoverNetwork(const QByteArray& written);

    [[nodiscard]] bool isReady() const;

    // The picture four times as wide and as high, by so many threads that let
    // everything else go first. Empty when stop became true on the way.
    [[nodiscard]] Colours enlarged(const Colours& small,
                                   int threads,
                                   const std::atomic<bool>& stop,
                                   ConvolveRows convolve = fastestConvolution()) const;

private:
    struct Layer {
        int in = 0;
        int out = 0;
        std::vector<float> weights;
        std::vector<float> bias;
        std::vector<float> slopes;
    };

    std::vector<Layer> m_layers;
};

}  // namespace lw::artwork
