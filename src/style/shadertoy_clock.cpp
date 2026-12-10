#include "style/shadertoy_clock.h"

#include <algorithm>
#include <cmath>

namespace lw::style {
namespace {

// Kept small enough that a float on the card never loses the fraction of a
// second: a day of desktop is far past where a float can still count
// frames. A shader that loops sooner than this never sees the seam.
constexpr qreal kWrapSeconds = 3600.0;

// How long the sound takes to die away once the music stops: about this
// long to fall to a third, the way the needle of a meter falls rather
// than the way a light goes out.
constexpr qreal kReleaseMs = 260.0;

// Below this a value is nothing, and the sound has settled.
constexpr float kSettled = 0.004F;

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
    m_sinceAudioMs += elapsedMs;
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

    const bool heard = active && frame.shadertoyFft.size() == kWidth &&
                       frame.shadertoyWave.size() == kWidth;

    if (m_audio.size() != kAudioSize) {
        m_audio = audio();
    }

    const qreal elapsed = m_sinceAudioMs;
    m_sinceAudioMs = 0.0;

    if (heard) {
        for (int index = 0; index < kWidth; ++index) {
            m_audio[index] = frame.shadertoyFft.at(index);
            m_audio[kWidth + index] = frame.shadertoyWave.at(index);
        }
        const auto drum = [](qreal value) {
            return static_cast<float>(std::clamp<qreal>(value, 0.0, 1.0));
        };
        m_audio[2 * kWidth] = drum(frame.kick);
        m_audio[2 * kWidth + 1] = drum(frame.snare);
        m_audio[2 * kWidth + 2] = drum(frame.hat);
        m_audio[2 * kWidth + 3] = drum(frame.beatStrength);
        m_fading = false;
        return;
    }

    // The music has stopped, or there is none to hear. Rather than every
    // bar and every swell dropping to nothing between one frame and the
    // next -- which a shader drawing the spectrum shows as the whole of it
    // snapping shut -- what was heard dies away, and the scene keeps being
    // drawn until it has.
    const auto keep = static_cast<float>(std::exp(-elapsed / kReleaseMs));
    bool still = false;
    for (int index = 0; index < kWidth; ++index) {
        float& level = m_audio[index];
        level = level * keep;
        if (level < kSettled) {
            level = 0.0F;
        }
        still = still || level > 0.0F;

        float& wave = m_audio[kWidth + index];
        wave = 0.5F + (wave - 0.5F) * keep;
        if (std::abs(wave - 0.5F) < kSettled) {
            wave = 0.5F;
        }
        still = still || wave != 0.5F;
    }
    for (int drum = 0; drum < kDrums; ++drum) {
        float& hit = m_audio[2 * kWidth + drum];
        hit = hit * keep;
        if (hit < kSettled) {
            hit = 0.0F;
        }
        still = still || hit > 0.0F;
    }
    m_fading = still;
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
    return !m_moving && !m_fading;
}

}  // namespace lw::style
