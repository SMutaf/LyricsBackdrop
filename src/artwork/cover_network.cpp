#include "artwork/cover_network.h"

#include <QFile>
#include <QLoggingCategory>
#include <QThread>
#include <QtEndian>
#include <qfloat16.h>

#include <algorithm>
#include <barrier>
#include <cstring>
#include <memory>

namespace lw::artwork {
namespace {

Q_LOGGING_CATEGORY(logNetwork, "lw.artwork.network")

// The numbers of the network, read one after another.
class Reader {
public:
    explicit Reader(const QByteArray& bytes) : m_bytes(bytes) {}

    [[nodiscard]] bool take(const char* expected) {
        const qsizetype length = static_cast<qsizetype>(std::strlen(expected));
        const bool there = m_bytes.mid(m_at, length) == expected;
        m_at += length;
        return there;
    }

    [[nodiscard]] int number() {
        if (m_at + 4 > m_bytes.size()) {
            m_at = m_bytes.size() + 1;
            return 0;
        }
        const auto value = qFromLittleEndian<quint32>(m_bytes.constData() + m_at);
        m_at += 4;
        return value > 4096 ? 0 : static_cast<int>(value);
    }

    [[nodiscard]] std::vector<float> halves(std::size_t count) {
        const auto length = static_cast<qsizetype>(count * 2);
        if (m_at + length > m_bytes.size()) {
            m_at = m_bytes.size() + 1;
            return {};
        }
        std::vector<float> values(count);
        const char* const from = m_bytes.constData() + m_at;
        for (std::size_t i = 0; i < count; ++i) {
            const auto bits = qFromLittleEndian<quint16>(from + i * 2);
            qfloat16 half;
            std::memcpy(&half, &bits, sizeof half);
            values[i] = static_cast<float>(half);
        }
        m_at += length;
        return values;
    }

    // Everything asked for was there, and nothing is left over.
    [[nodiscard]] bool isWhole() const {
        return m_at == m_bytes.size();
    }

private:
    const QByteArray& m_bytes;
    qsizetype m_at = 0;
};

}  // namespace

const CoverNetwork& CoverNetwork::carried() {
    static const CoverNetwork network = [] {
        QFile file(QStringLiteral(":/lw/artwork/cover_network.bin"));
        if (!file.open(QIODevice::ReadOnly)) {
            return CoverNetwork(QByteArray{});
        }
        return CoverNetwork(file.readAll());
    }();
    return network;
}

CoverNetwork::CoverNetwork(const QByteArray& written) {
    Reader reader(written);
    if (!reader.take("LWCN")) {
        qCWarning(logNetwork) << "the network that enlarges covers is not there";
        return;
    }

    std::vector<Layer> layers(static_cast<std::size_t>(reader.number()));
    int before = 3;
    for (Layer& layer : layers) {
        layer.in = reader.number();
        layer.out = reader.number();
        if (layer.in != before || layer.out <= 0 || layer.out % kBlock != 0) {
            qCWarning(logNetwork) << "the network that enlarges covers makes no sense";
            return;
        }
        before = layer.out;

        const auto in = static_cast<std::size_t>(layer.in);
        const auto out = static_cast<std::size_t>(layer.out);
        const std::vector<float> weights = reader.halves(out * in * 9);
        layer.bias = reader.halves(out);
        layer.slopes = reader.halves(out);
        if (weights.empty() || layer.bias.empty() || layer.slopes.empty()) {
            qCWarning(logNetwork) << "the network that enlarges covers is cut short";
            return;
        }

        // From [out][in][place] to the order they are used in.
        layer.weights.resize(weights.size());
        for (std::size_t to = 0; to < out; ++to) {
            for (std::size_t from = 0; from < in; ++from) {
                for (std::size_t place = 0; place < 9; ++place) {
                    layer.weights[((to / kBlock * 9 + place) * in + from) * kBlock + to % kBlock] =
                        weights[(to * in + from) * 9 + place];
                }
            }
        }
    }

    // The last layer gives the three colours of each of the pixels that one
    // pixel becomes.
    if (!reader.isWhole() || before != 3 * kTimes * kTimes) {
        qCWarning(logNetwork) << "the network that enlarges covers is not the one expected";
        return;
    }
    m_layers = std::move(layers);
}

bool CoverNetwork::isReady() const {
    return !m_layers.empty();
}

Colours CoverNetwork::enlarged(const Colours& small,
                               int threads,
                               const std::atomic<bool>& stop,
                               ConvolveRows convolve) const {
    const auto width = static_cast<std::size_t>(std::max(0, small.width));
    const auto height = static_cast<std::size_t>(std::max(0, small.height));
    if (!isReady() || small.isEmpty() || small.values.size() != width * height * 3) {
        return {};
    }

    // Two pictures of as many channels as any layer has, each with a border
    // of nothing: a layer reads one and writes the other, and then the other
    // way about. The border is never written, and since a layer sees its
    // picture by its own number of channels, the border is laid anew wherever
    // that number changes, which is at the first layer and at the last.
    int widest = 0;
    for (const Layer& layer : m_layers) {
        widest = std::max({widest, layer.in, layer.out});
    }
    const std::size_t size = (width + 2) * (height + 2) * static_cast<std::size_t>(widest);
    std::vector<float> one(size, 0.0F);
    std::vector<float> other(size, 0.0F);

    for (std::size_t y = 0; y < height; ++y) {
        std::copy_n(small.values.data() + y * width * 3, width * 3,
                    one.data() + ((y + 1) * (width + 2) + 1) * 3);
    }

    float* source = one.data();
    float* target = other.data();
    std::size_t at = 0;
    bool stopped = false;
    std::atomic<int> next = 0;

    // Between two layers, when every thread is done with the first of them.
    const auto turn = [&]() noexcept {
        std::swap(source, target);
        next = 0;
        ++at;
        stopped = stop;
        if (at < m_layers.size() && m_layers[at].out != m_layers[at - 1].in) {
            std::fill_n(target, size, 0.0F);
        }
    };

    threads = std::clamp(threads, 1, 16);
    std::barrier gate(threads, turn);

    // Rows are handed out a few at a time rather than shared out beforehand:
    // these threads are the last to be given a processor, and one that has to
    // wait for it would hold up all the others.
    const auto work = [&] {
        constexpr int kRows = 8;
        while (at < m_layers.size() && !stopped) {
            const Layer& layer = m_layers[at];
            const Convolution step{layer.in, layer.out, layer.weights.data(), layer.bias.data(),
                                   layer.slopes.data()};
            for (int row = next.fetch_add(kRows); row < small.height; row = next.fetch_add(kRows)) {
                convolve(step, source, target, small.width, row,
                         std::min(small.height, row + kRows));
            }
            gate.arrive_and_wait();
        }
    };

    std::vector<std::unique_ptr<QThread>> helpers;
    for (int i = 1; i < threads; ++i) {
        helpers.emplace_back(QThread::create(work));
        helpers.back()->start(QThread::LowestPriority);
    }
    work();
    for (const std::unique_ptr<QThread>& helper : helpers) {
        helper->wait();
    }
    if (stopped) {
        return {};
    }

    // What came out is what to add to the picture made larger the plainest
    // way, each pixel become a square of them.
    Colours large{small.width * kTimes, small.height * kTimes, {}};
    large.values.resize(width * height * 3 * kTimes * kTimes);
    constexpr std::size_t kSide = kTimes;
    constexpr std::size_t kOut = 3 * kSide * kSide;
    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const float* const pixel = source + ((y + 1) * (width + 2) + x + 1) * kOut;
            const float* const was = small.values.data() + (y * width + x) * 3;
            for (std::size_t row = 0; row < kSide; ++row) {
                float* to =
                    large.values.data() + ((y * kSide + row) * width * kSide + x * kSide) * 3;
                for (std::size_t column = 0; column < kSide; ++column) {
                    for (std::size_t colour = 0; colour < 3; ++colour) {
                        *to++ = was[colour] + pixel[(colour * kSide + row) * kSide + column];
                    }
                }
            }
        }
    }
    return large;
}

}  // namespace lw::artwork
