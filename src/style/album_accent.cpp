#include "style/album_accent.h"

#include <QBuffer>
#include <QImage>
#include <QImageReader>
#include <QList>
#include <QSize>

#include <algorithm>
#include <cstdlib>

namespace lw::style {
namespace {

// Covers are big and the answer is coarse, so the picture is read small.
// Scaling to this first turns a megapixel of work into a few thousand pixels
// of it, and the answer does not change.
constexpr int kSampleEdge = 64;

struct Bucket {
    qint64 count = 0;
    qint64 hue = 0;
    qint64 saturation = 0;
    qint64 lightness = 0;
};

}  // namespace

QColor accentFromArtwork(const QImage& artwork) {
    if (artwork.isNull()) {
        return {};
    }

    const QImage sampled =
        artwork.scaled(kSampleEdge, kSampleEdge, Qt::IgnoreAspectRatio, Qt::FastTransformation)
            .convertToFormat(QImage::Format_RGB32);
    if (sampled.isNull()) {
        return {};
    }

    QList<Bucket> buckets(kHueBuckets);

    for (int y = 0; y < sampled.height(); ++y) {
        for (int x = 0; x < sampled.width(); ++x) {
            const QColor pixel = sampled.pixelColor(x, y);

            int hue = 0;
            int saturation = 0;
            int lightness = 0;
            pixel.getHsl(&hue, &saturation, &lightness);

            // Grey has no hue to speak of, and neither has anything almost
            // black or almost white.
            if (hue < 0 || saturation < kMinimumSaturation || lightness < 24 || lightness > 232) {
                continue;
            }

            Bucket& bucket = buckets[(hue * kHueBuckets) / 360 % kHueBuckets];
            ++bucket.count;
            bucket.hue += hue;
            bucket.saturation += saturation;
            bucket.lightness += lightness;
        }
    }

    const auto busiest = std::max_element(
        buckets.cbegin(), buckets.cend(), [](const Bucket& left, const Bucket& right) {
            return left.count < right.count;
        });

    if (busiest == buckets.cend() || busiest->count == 0) {
        // A cover with no colour in it. Saying so is better than offering a
        // grey nobody would have chosen.
        return {};
    }

    const int hue = static_cast<int>(busiest->hue / busiest->count);
    const int saturation = static_cast<int>(busiest->saturation / busiest->count);
    const int lightness = static_cast<int>(busiest->lightness / busiest->count);

    return QColor::fromHsl(hue, saturation, std::max(lightness, kMinimumLightness));
}

QList<QColor> paletteFromArtwork(const QImage& artwork, int count) {
    if (artwork.isNull() || count <= 0) {
        return {};
    }

    const QImage sampled =
        artwork.scaled(kSampleEdge, kSampleEdge, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            .convertToFormat(QImage::Format_RGB32);

    // Boxes of colour: twelve hues, each in four steps of lightness, and
    // four more for the greys, which have no hue.
    constexpr int kHues = 12;
    constexpr int kSteps = 4;
    struct Box {
        qint64 count = 0;
        qint64 red = 0;
        qint64 green = 0;
        qint64 blue = 0;
    };
    QList<Box> boxes((kHues + 1) * kSteps);

    for (int y = 0; y < sampled.height(); ++y) {
        for (int x = 0; x < sampled.width(); ++x) {
            const QColor pixel = sampled.pixelColor(x, y);
            int hue = 0;
            int saturation = 0;
            int lightness = 0;
            pixel.getHsl(&hue, &saturation, &lightness);

            const int step = std::min(kSteps - 1, lightness * kSteps / 256);
            const int column = (hue < 0 || saturation < 40) ? kHues : (hue * kHues / 360) % kHues;
            Box& box = boxes[column * kSteps + step];
            ++box.count;
            box.red += pixel.red();
            box.green += pixel.green();
            box.blue += pixel.blue();
        }
    }

    std::sort(boxes.begin(), boxes.end(),
              [](const Box& left, const Box& right) { return left.count > right.count; });

    // The busiest first, skipping any too like one already taken, and
    // anything too small a part of the picture to be part of its look.
    const qint64 least = static_cast<qint64>(sampled.width()) * sampled.height() / 200;
    QList<QColor> taken;
    for (const Box& box : boxes) {
        if (box.count <= least || taken.size() >= count) {
            break;
        }
        const QColor colour(static_cast<int>(box.red / box.count),
                            static_cast<int>(box.green / box.count),
                            static_cast<int>(box.blue / box.count));
        const bool alike = std::any_of(taken.cbegin(), taken.cend(), [&](const QColor& other) {
            return std::abs(other.red() - colour.red()) + std::abs(other.green() - colour.green()) +
                       std::abs(other.blue() - colour.blue()) <
                   48;
        });
        if (!alike) {
            taken.append(colour);
        }
    }

    std::sort(taken.begin(), taken.end(), [](const QColor& left, const QColor& right) {
        return left.lightness() > right.lightness();
    });
    return taken;
}

QColor accentFromArtwork(const QByteArray& imageData) {
    if (imageData.isEmpty()) {
        return {};
    }

    // Bytes that are not a picture are not a failure worth reporting: there
    // is simply no colour to borrow.
    return accentFromArtwork(smallArtwork(imageData));
}

QImage smallArtwork(const QByteArray& imageData, int edge) {
    QBuffer bytes;
    bytes.setData(imageData);
    if (!bytes.open(QIODevice::ReadOnly)) {
        return {};
    }

    QImageReader reader(&bytes);
    const QSize full = reader.size();
    if (full.isValid() && (full.width() > edge || full.height() > edge)) {
        reader.setScaledSize(full.scaled(edge, edge, Qt::KeepAspectRatio));
    }
    return reader.read();
}

}  // namespace lw::style
