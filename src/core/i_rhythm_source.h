#pragma once

#include <QObject>
#include <QtGlobal>

namespace lw::core {

// Where the beat comes from.
//
// Nothing produces a beat yet. This exists so that animation properties have
// something to be bound to when something does: an implementation that
// listens to the audio, or one driven by a tempo the lyrics file states, can
// be dropped in without the view or the style document changing shape.
//
// Everything is offered as a property so that QML can follow it. A view that
// reads `beatStrength` today reads zero and animates nothing, which is the
// right thing for a desktop with no beat detection on it.
class IRhythmSource : public QObject {
    Q_OBJECT

    // How strong the beat is right now, from nothing to full. It falls back
    // towards zero between beats, so a binding on it is a curve rather than
    // a switch.
    Q_PROPERTY(qreal beatStrength READ beatStrength NOTIFY beatStrengthChanged)

    // Beats per minute, or zero when nothing knows.
    Q_PROPERTY(qreal tempoBpm READ tempoBpm NOTIFY tempoChanged)

    // False when there is nothing listening. An animation bound to the beat
    // has to be able to tell "no beat right now" from "no beat ever", because
    // the second one means it should stand still rather than wait.
    Q_PROPERTY(bool active READ isActive NOTIFY activeChanged)

public:
    explicit IRhythmSource(QObject* parent = nullptr) : QObject(parent) {}

    [[nodiscard]] virtual qreal beatStrength() const = 0;
    [[nodiscard]] virtual qreal tempoBpm() const = 0;
    [[nodiscard]] virtual bool isActive() const = 0;

signals:
    // A beat landed. Carries its strength so that one handler can serve a
    // gentle beat and a hard one.
    void beat(qreal strength);

    void beatStrengthChanged();
    void tempoChanged();
    void activeChanged(bool active);
};

// The one there is: it hears nothing and says so.
//
// Not a placeholder to be replaced, but what a machine with no beat detection
// uses for good. Everything bound to the beat reads zero and stands still.
class SilentRhythmSource final : public IRhythmSource {
    Q_OBJECT

public:
    explicit SilentRhythmSource(QObject* parent = nullptr) : IRhythmSource(parent) {}

    [[nodiscard]] qreal beatStrength() const override {
        return 0.0;
    }

    [[nodiscard]] qreal tempoBpm() const override {
        return 0.0;
    }

    [[nodiscard]] bool isActive() const override {
        return false;
    }
};

}  // namespace lw::core
