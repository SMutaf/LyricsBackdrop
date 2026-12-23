#pragma once

#include "core/music_state.h"

#include <QList>
#include <QMetaType>
#include <QObject>
#include <QtGlobal>

namespace lw::core {

// What the music is doing this instant.
//
// One value type for the whole answer, because every part of it is measured
// from the same block of audio: handing them over one at a time would let a
// listener read a beat from one moment and a bass level from another.
struct RhythmFrame {
    // How loud each part of the spectrum is, from nothing to full. The
    // ranges they cover are the analyser's business, not the listener's.
    qreal bass = 0.0;
    qreal mid = 0.0;
    qreal treble = 0.0;

    // How strong the beat is right now. It falls back towards zero between
    // beats, so a binding on it is a curve rather than a switch.
    qreal beatStrength = 0.0;

    // And the drums apart: a kick, a snare and a hi-hat, each heard as a
    // sudden rise in its own part of the spectrum and each falling back
    // towards zero the same way the beat does. A visual that answers the
    // kick with one thing and the hi-hat with another is one the eye can
    // follow the rhythm in; a single beat for everything is a pulse.
    qreal kick = 0.0;
    qreal snare = 0.0;
    qreal hat = 0.0;

    // Beats per minute, or zero when nothing knows yet.
    qreal tempoBpm = 0.0;

    // Where this instant sits between one beat and the next, from zero to
    // one. Something that should sweep rather than pulse binds to this.
    qreal tempoPhase = 0.0;

    // The spectrum, as however many log-spaced bands were asked for, each
    // from nothing to full. Empty until something is listening.
    QList<qreal> bins;

    // What those bands cover, lowest and highest, in cycles a second. Zero
    // when there are none: anything that wants a range of frequencies
    // rather than a band needs to know what a band is.
    qreal binLowHz = 0.0;
    qreal binHighHz = 0.0;

    // The sound the way Shadertoy hands it to a shader: 512 values of
    // spectrum, from nothing up to half the sample rate, each the level in
    // decibels between -100 and -30 put on nothing to one and smoothed the
    // way a browser smooths it; and 512 of the waveform itself, the latest
    // samples, with a half for silence. Empty until something is listening.
    QList<float> shadertoyFft;
    QList<float> shadertoyWave;

    // And what the music has been doing over the last several seconds,
    // which is a different question from any of the above. It rides along
    // here for the same reason everything else does: it was worked out from
    // the same sound, and handing it over separately would let a listener
    // read a drop from one moment and a level from another.
    MusicState music;
};

// Where the beat comes from.
//
// Animation properties bind to this. What is behind it may be the sound
// coming out of the speakers, a tempo the lyrics file states, or a pretence
// for the editor's preview; none of that reaches whoever is bound to it.
//
// The values live here rather than behind pure virtuals: every source
// measures the same things, and a source that had to write out seven getters
// would be a source with seven chances to disagree with the others. What an
// implementation does is produce frames.
class IRhythmSource : public QObject {
    Q_OBJECT

    Q_PROPERTY(qreal bass READ bass NOTIFY changed)
    Q_PROPERTY(qreal mid READ mid NOTIFY changed)
    Q_PROPERTY(qreal treble READ treble NOTIFY changed)
    Q_PROPERTY(qreal beatStrength READ beatStrength NOTIFY changed)
    Q_PROPERTY(qreal kick READ kick NOTIFY changed)
    Q_PROPERTY(qreal tempoBpm READ tempoBpm NOTIFY changed)
    Q_PROPERTY(qreal tempoPhase READ tempoPhase NOTIFY changed)
    Q_PROPERTY(QList<qreal> bins READ bins NOTIFY changed)

    // False when there is nothing listening. An animation bound to the beat
    // has to be able to tell "no beat right now" from "no beat ever", because
    // the second one means it should stand still rather than wait.
    Q_PROPERTY(bool active READ isActive NOTIFY activeChanged)

public:
    explicit IRhythmSource(QObject* parent = nullptr) : QObject(parent) {}

    [[nodiscard]] const RhythmFrame& frame() const {
        return m_frame;
    }

    [[nodiscard]] qreal bass() const {
        return m_frame.bass;
    }

    [[nodiscard]] qreal mid() const {
        return m_frame.mid;
    }

    [[nodiscard]] qreal treble() const {
        return m_frame.treble;
    }

    [[nodiscard]] qreal beatStrength() const {
        return m_frame.beatStrength;
    }

    [[nodiscard]] qreal kick() const {
        return m_frame.kick;
    }

    [[nodiscard]] qreal tempoBpm() const {
        return m_frame.tempoBpm;
    }

    [[nodiscard]] qreal tempoPhase() const {
        return m_frame.tempoPhase;
    }

    [[nodiscard]] QList<qreal> bins() const {
        return m_frame.bins;
    }

    [[nodiscard]] bool isActive() const {
        return m_active;
    }

signals:
    // A beat landed. Carries its strength so that one handler can serve a
    // gentle beat and a hard one.
    void beat(qreal strength);

    // Something just landed -- a beat or any of the drums -- in the frame
    // that is about to be handed over. For whoever draws to draw now rather
    // than at its next tick: a hit waited on is a hit seen late.
    void hit();

    // The frame changed. One signal for all of it, because all of it was
    // measured together.
    void changed();

    void activeChanged(bool active);

protected:
    // What an implementation does: hand over what it just measured.
    void setFrame(const RhythmFrame& frame) {
        m_frame = frame;
        emit changed();
    }

    void setActive(bool active) {
        if (m_active == active) {
            return;
        }

        m_active = active;
        emit activeChanged(m_active);
    }

private:
    RhythmFrame m_frame;
    bool m_active = false;
};

// The one for a machine that is not listening: it hears nothing and says so.
//
// Not a placeholder to be replaced, but what a desktop with no audio capture
// uses for good. Everything bound to the beat reads zero and stands still.
class SilentRhythmSource final : public IRhythmSource {
    Q_OBJECT

public:
    explicit SilentRhythmSource(QObject* parent = nullptr) : IRhythmSource(parent) {}
};

}  // namespace lw::core

Q_DECLARE_METATYPE(lw::core::RhythmFrame)
