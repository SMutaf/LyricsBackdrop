#pragma once

#include <QImage>

namespace lw::artwork {

// A ground in the colours of a cover: the cover itself so far out of focus
// that nothing of it is left but where its colours were, and a little darker,
// so that what is put on it stands out.
//
// Square, `side` pixels each way. Nothing, for a picture that is nothing.
[[nodiscard]] QImage coverBackdrop(const QImage& cover, int side);

}  // namespace lw::artwork
