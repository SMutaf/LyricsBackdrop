#pragma once

#include "core/i_rhythm_source.h"

#include <algorithm>

#include <QtGlobal>

namespace lw::style {

// The three drums as one effect hears them: how hard each is sounding, and
// whether one has just landed.
//
// Every effect listens to them the same way, which is why it is here: a
// hit is the moment a drum's level jumps, not the level it decays from,
// and a source that does not tell the drums apart -- the invented one, an
// older one -- leaves all three at nothing, which `apart` says so that an
// effect can go on answering the beat alone instead.
class DrumHits {
public:
    // What a level has to reach, and how far it has to jump, to be a hit.
    static constexpr qreal kFrom = 0.2;
    static constexpr qreal kRise = 0.08;

    // How long the drums count as told apart after one was last heard.
    static constexpr qreal kHeardForSeconds = 2.0;

    void hear(const core::RhythmFrame& frame, bool active, qreal seconds) {
        const auto level = [active](qreal value) {
            return active ? std::clamp<qreal>(value, 0.0, 1.0) : 0.0;
        };

        const qreal kickNow = level(frame.kick);
        const qreal snareNow = level(frame.snare);
        const qreal hatNow = level(frame.hat);

        kickLanded = landed(kickNow, kick);
        snareLanded = landed(snareNow, snare);
        hatLanded = landed(hatNow, hat);

        kick = kickNow;
        snare = snareNow;
        hat = hatNow;

        if (kick > 0.0 || snare > 0.0 || hat > 0.0) {
            m_heardFor = kHeardForSeconds;
        } else {
            m_heardFor = std::max<qreal>(0.0, m_heardFor - seconds);
        }
        apart = m_heardFor > 0.0;
    }

    [[nodiscard]] static bool landed(qreal now, qreal before) {
        return now >= kFrom && now > before + kRise;
    }

    qreal kick = 0.0;
    qreal snare = 0.0;
    qreal hat = 0.0;

    bool kickLanded = false;
    bool snareLanded = false;
    bool hatLanded = false;

    // Whether the drums are being told apart at all just now.
    bool apart = false;

private:
    qreal m_heardFor = 0.0;
};

}  // namespace lw::style
