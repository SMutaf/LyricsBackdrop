#include "style/shadertoy_clock.h"

#include <algorithm>
#include <cmath>

namespace lw::style {
namespace {

// Kept small enough that a float on the card never loses the fraction of a
// second: a day of desktop is far past where a float can still count
// frames. A shader that loops sooner than this never sees the seam.
constexpr qreal kWrapSeconds = 3600.0;

}  // namespace

void ShadertoyClock::setSpeed(qreal speed) {
    m_speed = std::clamp<qreal>(speed, 0.0, 10.0);
}

void ShadertoyClock::setFrameRate(int framesPerSecond) {
    m_frameRate = std::clamp(framesPerSecond, 0, 1000);
}

void ShadertoyClock::advance(const core::RhythmFrame& frame,
                             bool active,
                             bool playing,
                             int elapsedMs) {
    if (elapsedMs <= 0) {
        return;
    }

    m_moving = playing;
    if (playing) {
        const qreal step = elapsedMs / 1000.0 * m_speed;
        m_running = std::fmod(m_running + step, kWrapSeconds);
        m_owed += step;
        m_playedSinceShown = true;
    }

    // Due once a picture's worth of time has gone by. Half a step early
    // counts: steps come in whole milliseconds, and thirty a second on a
    // sixty a second screen is every other step only if 16 and 17 add up
    // to a thirtieth of a second, which they just fail to.
    m_sinceShownMs += elapsedMs;
    if (m_frameRate > 0) {
        const qreal interval = 1000.0 / m_frameRate;
        if (m_sinceShownMs + elapsedMs * 0.5 < interval) {
            return;
        }
        m_sinceShownMs -= interval;

        // Behind by more than a picture -- a stall, a sleep: start again
        // rather than hand out several at once.
        m_sinceShownMs = std::clamp(m_sinceShownMs, -interval, interval);
    } else {
        m_sinceShownMs = 0.0;
    }

    m_time = m_running;
    m_timeDelta = m_owed;
    m_owed = 0.0;
    if (m_playedSinceShown) {
        ++m_frame;
    }
    m_playedSinceShown = false;

    m_audio.resize(kAudioSize);

    const bool heard = active && frame.shadertoyFft.size() == kWidth &&
                       frame.shadertoyWave.size() == kWidth;
    for (int index = 0; index < kWidth; ++index) {
        m_audio[index] = heard ? frame.shadertoyFft.at(index) : 0.0F;
        m_audio[kWidth + index] = heard ? frame.shadertoyWave.at(index) : 0.5F;
    }

    const auto drum = [active](qreal value) {
        return active ? static_cast<float>(std::clamp<qreal>(value, 0.0, 1.0)) : 0.0F;
    };
    m_audio[2 * kWidth] = drum(frame.kick);
    m_audio[2 * kWidth + 1] = drum(frame.snare);
    m_audio[2 * kWidth + 2] = drum(frame.hat);
    m_audio[2 * kWidth + 3] = drum(frame.beatStrength);
}

qreal ShadertoyClock::time() const {
    return m_time;
}

qreal ShadertoyClock::timeDelta() const {
    return m_timeDelta;
}

int ShadertoyClock::frameCount() const {
    return m_frame;
}

QList<float> ShadertoyClock::audio() const {
    if (m_audio.size() == kAudioSize) {
        return m_audio;
    }

    // Not moved on yet: silence.
    QList<float> silent(kAudioSize, 0.0F);
    std::fill(silent.begin() + kWidth, silent.begin() + 2 * kWidth, 0.5F);
    return silent;
}

bool ShadertoyClock::isAtRest() const {
    return !m_moving;
}

}  // namespace lw::style
