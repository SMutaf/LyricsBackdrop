#pragma once

#include "core/i_rhythm_source.h"
#include "style/reaction_engine.h"
#include "style/style_document.h"

#include <QElapsedTimer>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

namespace lw::style {

// A style document as QML reads it, with the music already applied.
//
// Every layer is offered as a map of resolved values rather than as a
// property per setting. That is what makes the architecture requirement
// hold: a new property appears in the map the moment it is in the schema, so
// neither this class nor the QML that reads it has to be touched to draw
// with it or to offer a control for it.
//
// What the music is doing to those values is applied here too, because this
// is where the document meets the thing that draws it. A scene with no
// reactions in it costs nothing: there is no clock, no frame and no signal
// until something is bound to the music.
class StyleModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString name READ name NOTIFY changed)

    // Layer id to the layer's resolved values. Everything the document
    // holds, including layers this build's view does not know how to draw.
    Q_PROPERTY(QVariantMap layers READ layers NOTIFY changed)

    // The two the view necessarily knows about, offered by name.
    Q_PROPERTY(QVariantMap lyrics READ lyrics NOTIFY changed)
    Q_PROPERTY(QVariantMap background READ background NOTIFY changed)

    // Everything drawn, in the order it is drawn, as the music has it this
    // instant. A path's points arrive already waved.
    Q_PROPERTY(QVariantList elements READ elements NOTIFY elementsChanged)

    // True while anything in this scene follows the music.
    Q_PROPERTY(bool reacting READ isReacting NOTIFY changed)

    // True while that is actually happening: something is bound to the
    // music and the music is playing.
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged)

public:
    explicit StyleModel(QObject* parent = nullptr);

    [[nodiscard]] const StyleDocument& document() const;
    void setDocument(const StyleDocument& document);

    // Reads a document that arrived as data, which is how it reaches a view
    // running in another process.
    void setFromJson(const QJsonObject& object);

    void resetToDefaults();

    // Whose beat the scene follows. Null leaves it still. The source must
    // outlive this model.
    void setRhythmSource(core::IRhythmSource* source);

    [[nodiscard]] QString name() const;
    [[nodiscard]] QVariantMap layers() const;
    [[nodiscard]] QVariantMap lyrics() const;
    [[nodiscard]] QVariantMap background() const;
    [[nodiscard]] QVariantList elements() const;

    [[nodiscard]] bool isReacting() const;
    [[nodiscard]] bool isMoving() const;

    // One value, for a caller that wants a single property rather than a
    // layer. QML has the maps; this is for C++ and for tests.
    [[nodiscard]] Q_INVOKABLE QVariant value(const QString& layerId, const QString& key) const;

    // Moves the scene on by that much, as the clock would. For the test
    // that has to say what a second of music did.
    void advance(int elapsedMs);

signals:
    void changed();
    void elementsChanged();
    void movingChanged();

private:
    void rebuild();
    void considerTicking();
    void tick();

    StyleDocument m_document;
    ReactionEngine m_engine;

    QPointer<core::IRhythmSource> m_rhythm;

    // Drawn ahead of anything being asked for it, because it is asked for
    // sixty times a second and read by every element on screen.
    QVariantList m_elements;

    // True when the words or the backdrop themselves follow the music,
    // which is the only case where the whole view has to be told that
    // something changed rather than just the scene.
    bool m_wordsReact = false;

    QTimer m_tick;
    QElapsedTimer m_since;

    // How far through the scene's own clock, for the waves that travel
    // along paths. It runs only while the scene is moving.
    qreal m_sceneTimeMs = 0.0;

    bool m_moving = false;
};

}  // namespace lw::style
