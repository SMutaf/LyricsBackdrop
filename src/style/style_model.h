#pragma once

#include "core/i_rhythm_source.h"
#include "style/concert_lights.h"
#include "style/pixel_heart.h"
#include "style/shadertoy_clock.h"
#include "style/ink_flow.h"
#include "style/particle_ring.h"
#include "style/reaction_engine.h"
#include "style/scene_element_model.h"
#include "style/spectrum_bars.h"
#include "style/spinning_record.h"
#include "style/style_document.h"
#include "style/wave_strings.h"

#include <QElapsedTimer>
#include <QHash>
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
    //
    // The list is for C++ and for tests. What draws the scene uses the model
    // beside it, because a list handed over sixty times a second is a list
    // the view rebuilds sixty times a second.
    Q_PROPERTY(QVariantList elements READ elements NOTIFY elementsChanged)
    Q_PROPERTY(QAbstractItemModel* scene READ scene CONSTANT)

    // Where the record is, for whatever has to be put beside it: a map of
    // present, x, y and size, with size as a fraction of the screen's
    // height like the element's own. Empty of a record when there is none.
    //
    // It changes with the document rather than with the frame: a record
    // turning does not move.
    Q_PROPERTY(QVariantMap recordPlace READ recordPlace NOTIFY changed)

    // Everything in the scene that sits somewhere and can be dragged, as
    // maps: which layer, the two keys a drag writes and what each is
    // counted from, where its middle is, and how big it is.
    Q_PROPERTY(QVariantList places READ places NOTIFY changed)

    // Where the scene is among the words and their card: "back", "middle"
    // or "front", and empty with no scene.
    Q_PROPERTY(QString sceneStacking READ sceneStacking NOTIFY changed)

    // The bloom over the scene: intensity, threshold and radius, and
    // `present` saying whether there is one. Re-read with the elements,
    // so that a reaction can carry its strength with the music.
    Q_PROPERTY(QVariantMap bloom READ bloom NOTIFY elementsChanged)

    // True while anything in this scene follows the music.
    Q_PROPERTY(bool reacting READ isReacting NOTIFY changed)

    // True while that is actually happening: something is bound to the
    // music and the music is playing.
    Q_PROPERTY(bool moving READ isMoving NOTIFY movingChanged)

    // True while nothing is drawing this scene: a card in a gallery that is
    // showing a picture of it. A resting scene does not step at all, however
    // the music goes -- thirty of them stepping sixty times a second for
    // nobody was what made the settings window crawl.
    Q_PROPERTY(bool resting READ isResting WRITE setResting NOTIFY restingChanged)

    // Whether a song is playing, which is a different question from whether
    // anybody is listening to the speakers: a record turns while a song
    // plays, whatever is coming out of them.
    Q_PROPERTY(bool playing READ isPlaying WRITE setPlaying NOTIFY playingChanged)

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
    [[nodiscard]] QVariantMap recordPlace() const;
    [[nodiscard]] QVariantList places() const;
    [[nodiscard]] QString sceneStacking() const;
    [[nodiscard]] QVariantMap bloom() const;
    [[nodiscard]] QAbstractItemModel* scene();

    [[nodiscard]] bool isResting() const;
    void setResting(bool resting);

    [[nodiscard]] bool isReacting() const;

    [[nodiscard]] bool isPlaying() const;
    void setPlaying(bool playing);

    // True while every string in the scene is straight, which is what says
    // a scene the music has left has finished settling.
    [[nodiscard]] bool areStringsAtRest() const;

    // And true once every drop of ink has finished drawing itself in. The
    // ink is the one thing here that cannot simply stop where it is, so a
    // scene holding any has to keep being drawn after the music has gone.
    [[nodiscard]] bool isInkAtRest() const;
    [[nodiscard]] bool isMoving() const;

    // One value, for a caller that wants a single property rather than a
    // layer. QML has the maps; this is for C++ and for tests.
    [[nodiscard]] Q_INVOKABLE QVariant value(const QString& layerId, const QString& key) const;

    // Moves the scene on by that much.
    //
    // Whatever is drawing the scene may call this once for every frame it
    // draws, which is better than any clock of ours: the motion is then as
    // smooth as the screen, and it stops while the screen is not drawing.
    // A scene driven that way puts its own timer away.
    //
    // It is also how a test says what a second of music did.
    Q_INVOKABLE void advance(qreal elapsedMs);

signals:
    void changed();
    void elementsChanged();
    void movingChanged();
    void playingChanged();
    void restingChanged();

private:
    void step(int elapsedMs);
    void rebuild();
    void configureStrings();
    void configureSpectra();
    void advanceStrings(const core::RhythmFrame& frame, bool active, int elapsedMs);
    void advanceRecords(int elapsedMs);
    [[nodiscard]] bool areRecordsAtRest() const;

    void advanceSpectra(const core::RhythmFrame& frame, bool active, int elapsedMs);
    [[nodiscard]] bool areSpectraAtRest() const;

    void advanceRings(const core::RhythmFrame& frame, bool active, int elapsedMs);
    [[nodiscard]] bool areRingsAtRest() const;

    void advanceLights(const core::RhythmFrame& frame, bool active, int elapsedMs);
    [[nodiscard]] bool areLightsAtRest() const;

    void advanceHearts(const core::RhythmFrame& frame, bool active, int elapsedMs);
    [[nodiscard]] bool areHeartsAtRest() const;
    void advanceShadertoys(const core::RhythmFrame& frame, bool active, int elapsedMs);
    [[nodiscard]] bool areShadertoysAtRest() const;

    void advanceInk(const core::RhythmFrame& frame, bool active, int elapsedMs);
    [[nodiscard]] QVariantList stateOfStrings(const QString& layerId) const;
    void considerTicking();
    void tick();

    StyleDocument m_document;
    ReactionEngine m_engine;

    QPointer<core::IRhythmSource> m_rhythm;

    // Drawn ahead of anything being asked for it, because it is asked for
    // sixty times a second and read by every element on screen.
    QVariantList m_elements;
    SceneElementModel m_scene;

    // True when the words or the backdrop themselves follow the music,
    // which is the only case where the whole view has to be told that
    // something changed rather than just the scene.
    bool m_wordsReact = false;

    // One set of strings per element that has them, kept between frames
    // because a ringing string is a thing with a memory.
    QHash<QString, WaveStrings> m_strings;

    // One per record in the scene, kept between frames because a record
    // that is slowing down is a thing with a memory.
    QHash<QString, SpinningRecord> m_records;

    // One row of bars per spectrum in the scene, kept between frames
    // because a bar on its way down is a thing with a memory.
    QHash<QString, SpectrumBars> m_spectra;

    // One ring per set of particles in the scene, kept between frames
    // because a ring letting go of a beat is a thing with a memory.
    QHash<QString, ParticleRing> m_rings;

    // One flow per drop of ink in the scene, kept between frames because
    // ink still carrying the last beat is a thing with a memory.
    QHash<QString, InkFlow> m_ink;

    // One rig per set of concert lights, kept between frames because a
    // head on its way to a new aim is a thing with a memory.
    QHash<QString, ConcertLights> m_lights;

    // One per pixel heart, kept because a pixel thrown out by the last beat
    // is still on its way home.
    QHash<QString, PixelHeart> m_hearts;
    QHash<QString, ShadertoyClock> m_shadertoys;

    bool m_playing = false;
    bool m_resting = false;

    // Only used while nothing else is advancing the scene. Something that
    // draws frames does it better, so the timer gives way to it.
    QTimer m_tick;
    QElapsedTimer m_since;
    bool m_drivenByFrames = false;

    // The part of a frame that was not a whole millisecond, kept so that
    // sixty frames of sixteen and two thirds add up to a second.
    qreal m_owedMs = 0.0;

    // How far through the scene's own clock, for the waves that travel
    // along paths. It runs only while the scene is moving.
    qreal m_sceneTimeMs = 0.0;

    bool m_moving = false;
};

}  // namespace lw::style
