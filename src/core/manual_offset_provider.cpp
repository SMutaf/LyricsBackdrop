#include "core/manual_offset_provider.h"

namespace lw::core {

ManualOffsetProvider::ManualOffsetProvider(qint64 offsetMs, QObject* parent)
    : IOffsetProvider(parent), m_offsetMs(offsetMs) {}

qint64 ManualOffsetProvider::offsetMs() const {
    return m_offsetMs;
}

void ManualOffsetProvider::setOffsetMs(qint64 offsetMs) {
    if (m_offsetMs == offsetMs) {
        return;
    }

    m_offsetMs = offsetMs;
    emit offsetChanged();
}

qint64 ManualOffsetProvider::offsetMsFor(const TrackInfo& track) const {
    // The manual offset is deliberately the same for every track.
    Q_UNUSED(track)
    return m_offsetMs;
}

}  // namespace lw::core
