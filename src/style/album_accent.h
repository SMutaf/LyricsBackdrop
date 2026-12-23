#pragma once

#include <QByteArray>
#include <QColor>
#include <QList>

class QImage;

namespace lw::style {

// A colour to borrow from a piece of album art.
//
// The question is not "what colour is this picture", which is usually a
// muddy brown, but "what colour from this picture can lyrics be written in".
// Those are different questions: the answer has to be bright enough and
// strong enough to read over a wallpaper, and most of a cover is neither.
//
// So the picture is sorted into coarse buckets of hue and the busiest bucket
// that is colourful enough wins. A cover with no colour in it at all has no
// answer, and says so with an invalid colour rather than offering grey.

// How much of the colour wheel one bucket covers. Coarse on purpose: two
// shades of the same red should count together rather than against each
// other.
inline constexpr int kHueBuckets = 24;

// Below this a pixel is grey as far as this is concerned, and grey lyrics
// over a wallpaper are lyrics nobody asked for.
inline constexpr int kMinimumSaturation = 60;

// Lyrics have to be read against whatever is behind them. Anything darker is
// lifted to this, which is what keeps a cover of black and dark blue from
// producing words that cannot be seen.
inline constexpr int kMinimumLightness = 150;

// An invalid colour means there was nothing worth taking.
[[nodiscard]] QColor accentFromArtwork(const QImage& artwork);

// The same, from whatever image format the platform handed over. An invalid
// colour also covers bytes that are not an image at all.
[[nodiscard]] QColor accentFromArtwork(const QByteArray& imageData);

// A cover read no larger than it takes to say what colours it has. The file
// may be of many megapixels, for a screen to show, and reading all of them
// stalls whoever asks; read small, it takes a moment. Null for bytes that are
// not a picture.
[[nodiscard]] QImage smallArtwork(const QByteArray& imageData, int edge = 256);

// The colours a cover is made of, as a painter would mix them to copy it:
// up to `count` of the most used, each as it is in the picture -- darks and
// greys included, unlike the accent -- no two alike, from the lightest to
// the darkest. Empty for a picture that is not there.
[[nodiscard]] QList<QColor> paletteFromArtwork(const QImage& artwork, int count = 5);

}  // namespace lw::style
