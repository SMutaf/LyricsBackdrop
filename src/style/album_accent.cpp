#include "style/album_accent.h"

#include <QImage>
#include <QList>

#include <algorithm>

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

QColor accentFromArtwork(const QByteArray& imageData) {
    if (imageData.isEmpty()) {
        return {};
    }

    QImage artwork;
    if (!artwork.loadFromData(imageData)) {
        // Bytes that are not a picture are not a failure worth reporting:
        // there is simply no colour to borrow.
        return {};
    }

    return accentFromArtwork(artwork);
}

}  // namespace lw::style
