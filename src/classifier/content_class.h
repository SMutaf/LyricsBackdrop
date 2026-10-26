#pragma once

#include <QObject>

namespace lw::classifier {
Q_NAMESPACE

// Whether what is playing is a song.
//
// Uncertain is a real answer and not a failure: plenty of media cannot be
// judged from its metadata alone. Callers are expected to treat it as "do not
// act": the notification rules, for instance, only ever speak up for Music.
enum class ContentClass {
    Music,
    NotMusic,
    Uncertain,
};
Q_ENUM_NS(ContentClass)

}  // namespace lw::classifier
