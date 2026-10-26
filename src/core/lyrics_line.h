#pragma once

#include <QMetaType>
#include <QString>
#include <QtGlobal>

namespace lw::core {

// One line of synced lyrics. `timeMs` is the position in the track at which
// the line becomes active, not a wall-clock time.
struct LyricsLine {
    qint64 timeMs = 0;
    QString text;

    bool operator==(const LyricsLine& other) const = default;
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::LyricsLine)
