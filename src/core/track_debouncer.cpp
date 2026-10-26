#include "core/track_debouncer.h"

namespace lw::core {

TrackDebouncer::TrackDebouncer(QObject* parent) : QObject(parent) {
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(kDefaultDelayMs);
    connect(&m_timer, &QTimer::timeout, this, &TrackDebouncer::publish);
}

int TrackDebouncer::delayMs() const {
    return m_timer.interval();
}

void TrackDebouncer::setDelayMs(int delayMs) {
    m_timer.setInterval(delayMs < 0 ? 0 : delayMs);
    if (m_hasPending) {
        m_timer.start();
    }
}

const TrackInfo& TrackDebouncer::settledTrack() const {
    return m_settled;
}

bool TrackDebouncer::hasPendingTrack() const {
    return m_hasPending;
}

void TrackDebouncer::submit(const TrackInfo& track) {
    if (track == m_settled) {
        m_timer.stop();
        m_pending = TrackInfo{};
        m_hasPending = false;
        return;
    }

    m_pending = track;
    m_hasPending = true;
    m_timer.start();
}

void TrackDebouncer::flush() {
    publish();
}

void TrackDebouncer::reset() {
    m_timer.stop();
    m_pending = TrackInfo{};
    m_hasPending = false;
    m_settled = TrackInfo{};
}

void TrackDebouncer::publish() {
    if (!m_hasPending) {
        return;
    }

    m_timer.stop();
    m_settled = m_pending;
    m_pending = TrackInfo{};
    m_hasPending = false;

    emit trackSettled(m_settled);
}

}  // namespace lw::core
