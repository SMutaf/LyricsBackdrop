#pragma once

#include "core/track_info.h"

#include <QObject>
#include <QtGlobal>

namespace lw::core {

// Supplies the timing offset applied to lyric timestamps.
//
// A positive offset means the lyrics should be shown later, a negative one
// earlier. The sync engine asks for an offset and does not care where it
// comes from, so providers can be swapped or composed: the manual offset from
// settings today, a per-track correction or an automatic estimator later.
class IOffsetProvider : public QObject {
    Q_OBJECT

public:
    explicit IOffsetProvider(QObject* parent = nullptr) : QObject(parent) {}

    [[nodiscard]] virtual qint64 offsetMsFor(const TrackInfo& track) const = 0;

signals:
    // The offset for the current track changed and anything scheduled from it
    // has to be recomputed.
    void offsetChanged();
};

}  // namespace lw::core
