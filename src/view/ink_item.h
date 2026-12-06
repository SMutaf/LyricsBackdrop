#pragma once

#include <QColor>
#include <QPointF>
#include <QQuickRhiItem>
#include <QString>
#include <QtGlobal>

namespace lw::view {

// Ink, flowing.
//
// A few hundred filaments carried about by a field that curls, each of them
// keeping the last few dozen places it has been. What is drawn is the line
// through those places: a hair-thin polyline, sharp, with clean paper
// between one strand and the next. Nothing is laid out and nothing returns
// to a resting place — a filament carries on from wherever the last frame
// left it until its life runs out, when its whole bundle is born again at
// the core.
//
// There is no sheet. An earlier version of this kept the strands on one,
// washed a little every frame, and a sheet washed a little every frame
// keeps a little of everything forever: the picture it gives is a haze, and
// what survives the wash is a smear of where a filament was rather than a
// line through where it went. No amount of tuning turns one into the other,
// which is why the record of places exists.
//
// All of it happens on the graphics card and stays there. Where every
// filament is lives in a pair of float textures that take turns being read
// and written, and where it has been in another pair. That needs a graphics
// device that can draw into a float texture; where there is none, whoever
// puts this on screen draws the still ink instead and this draws nothing.
class InkItem : public QQuickRhiItem {
    Q_OBJECT

    // How many filaments, and how many places each of them keeps. The
    // second is how long a strand is: there is nothing else deciding it,
    // because there is nothing left on the paper between frames.
    Q_PROPERTY(int count READ count WRITE setCount NOTIFY shapeChanged)
    Q_PROPERTY(int trailLength READ trailLength WRITE setTrailLength NOTIFY shapeChanged)

    // How much ink a strand carries and how wide its line is, as a share of
    // the paper's height.
    Q_PROPERTY(qreal strength READ strength WRITE setStrength NOTIFY lookChanged)
    Q_PROPERTY(qreal lineWidth READ lineWidth WRITE setLineWidth NOTIFY lookChanged)

    // How much the tail of a strand thins away, and how much fainter a
    // strand is the further it has gone from the core.
    Q_PROPERTY(qreal taper READ taper WRITE setTaper NOTIFY lookChanged)
    Q_PROPERTY(qreal fallOff READ fallOff WRITE setFallOff NOTIFY lookChanged)

    // How much the faint strands are softened, which is the only blur here
    // and is nothing by default.
    Q_PROPERTY(qreal depth READ depth WRITE setDepth NOTIFY lookChanged)

    // How many bundles are in use at all, how much of one travels
    // together, how big the curling is, and how long a bundle lives.
    Q_PROPERTY(qreal emission READ emission WRITE setEmission NOTIFY lookChanged)
    Q_PROPERTY(qreal coherence READ coherence WRITE setCoherence NOTIFY lookChanged)
    Q_PROPERTY(qreal noiseScale READ noiseScale WRITE setNoiseScale NOTIFY lookChanged)
    Q_PROPERTY(qreal life READ life WRITE setLife NOTIFY lookChanged)

    // How far the ink has been gathered back into the core, and how far
    // round the gathered cluster's breath has gone.
    Q_PROPERTY(qreal settle READ settle WRITE setSettle NOTIFY movedChanged)
    Q_PROPERTY(qreal clusterBreath READ clusterBreath WRITE setClusterBreath NOTIFY movedChanged)

    // Whether the strands are added to what is behind them or laid over it.
    Q_PROPERTY(bool added READ added WRITE setAdded NOTIFY lookChanged)

    // What the music is doing, which arrives already worked out. The bottom
    // of it throws the ink and squeezes the core, the middle sets how much
    // the flow curls, and the top puts a shiver on the strands and lifts
    // how brightly they are drawn.
    Q_PROPERTY(qreal burst READ burst WRITE setBurst NOTIFY movedChanged)
    Q_PROPERTY(qreal pulse READ pulse WRITE setPulse NOTIFY movedChanged)

    // What the music has been doing over seconds: how far the core is
    // drawn in and pulled out of round, and how much the ink is drifting
    // home of its own accord because the sound is being held rather than
    // struck.
    Q_PROPERTY(qreal squeeze READ squeeze WRITE setSqueeze NOTIFY movedChanged)
    Q_PROPERTY(qreal stretch READ stretch WRITE setStretch NOTIFY movedChanged)
    Q_PROPERTY(qreal gather READ gather WRITE setGather NOTIFY movedChanged)

    // How brightly the secondary emitters a drop lit are burning, how
    // many of them there are, and which burst this is.
    Q_PROPERTY(qreal secondary READ secondary WRITE setSecondary NOTIFY movedChanged)
    Q_PROPERTY(qreal secondaryCount READ secondaryCount WRITE setSecondaryCount NOTIFY movedChanged)
    Q_PROPERTY(qreal secondaryEpoch READ secondaryEpoch WRITE setSecondaryEpoch NOTIFY movedChanged)

    // Whether the ink is a heart rather than a dot: what it gathers into
    // and breathes as when the music stops, and the shape of the core it
    // is thrown out of while it plays.
    Q_PROPERTY(bool heart READ heart WRITE setHeart NOTIFY movedChanged)

    // Whether this is a drop of ink in water rather than bare filaments: a
    // knot of loops at the core, rays thrown on the beat, and veils that are
    // kept on a sheet of their own between frames, spreading and fading.
    //
    // The sheet is back, and it is not the haze the old one was. That one
    // was only washed by a share every frame, so a little of everything
    // stayed forever; this one is also cut by a fixed amount, so what is
    // faint enough goes to nothing and the paper between the veils is clean.
    // And the strands are still drawn sharp over it, from the record.
    Q_PROPERTY(bool veiled READ veiled WRITE setVeiled NOTIFY lookChanged)
    Q_PROPERTY(qreal brightness READ brightness WRITE setBrightness NOTIFY movedChanged)
    Q_PROPERTY(qreal flow READ flow WRITE setFlow NOTIFY movedChanged)
    Q_PROPERTY(qreal turbulence READ turbulence WRITE setTurbulence NOTIFY movedChanged)
    Q_PROPERTY(qreal detail READ detail WRITE setDetail NOTIFY movedChanged)
    Q_PROPERTY(qreal travelled READ travelled WRITE setTravelled NOTIFY movedChanged)
    Q_PROPERTY(QPointF core READ core WRITE setCore NOTIFY movedChanged)

    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY lookChanged)
    Q_PROPERTY(QColor colorTo READ colorTo WRITE setColorTo NOTIFY lookChanged)
    Q_PROPERTY(bool gradient READ gradient WRITE setGradient NOTIFY lookChanged)

    // How long a step is, in milliseconds. Nothing means the clock: the
    // ink is a thing with a memory, so what moves it is how long the last
    // frame really took.
    //
    // A number instead pins it, which is what lets the same ten seconds of
    // ink be rendered twice and come out the same — and what lets it be
    // rendered faster than it would be watched.
    Q_PROPERTY(qreal stepMs READ stepMs WRITE setStepMs NOTIFY lookChanged)

    // Somewhere to write the state out to, once, as a picture: red and
    // green are where each filament is, blue how fast it is going. For
    // looking at what the simulation thinks is happening when what it draws
    // says something has gone wrong.
    Q_PROPERTY(QString dumpStateTo READ dumpStateTo WRITE setDumpStateTo NOTIFY lookChanged)

    // And somewhere to write the record of places out to, once, as a list
    // of numbers: a column per filament, a row per moment, oldest first.
    // What a strand is is a question about this and nothing else, and no
    // amount of looking at the picture answers it.
    Q_PROPERTY(QString dumpTrailsTo READ dumpTrailsTo WRITE setDumpTrailsTo NOTIFY lookChanged)

    // Whether this machine can run the simulation at all.
    Q_PROPERTY(bool drawable READ drawable NOTIFY drawableChanged)

public:
    // The most filaments ever asked for, which bounds how big the state
    // can get. A square of texels holds them, so it is a square number.
    static constexpr int kMostParticles = 4096;

    // And how many places one of them may keep. Shorter than this and a
    // strand is a dash; longer and the oldest end of it was drawn in a
    // field that has since turned over, so the strand stops agreeing with
    // itself.
    static constexpr int kShortestTrail = 8;
    static constexpr int kLongestTrail = 64;

    explicit InkItem(QQuickItem* parent = nullptr);
    ~InkItem() override;

    [[nodiscard]] int count() const;
    void setCount(int count);

    [[nodiscard]] int trailLength() const;
    void setTrailLength(int trailLength);

    [[nodiscard]] qreal strength() const;
    void setStrength(qreal strength);

    [[nodiscard]] qreal lineWidth() const;
    void setLineWidth(qreal lineWidth);

    [[nodiscard]] qreal taper() const;
    void setTaper(qreal taper);

    [[nodiscard]] qreal fallOff() const;
    void setFallOff(qreal fallOff);

    [[nodiscard]] qreal depth() const;
    void setDepth(qreal depth);

    [[nodiscard]] qreal emission() const;
    void setEmission(qreal emission);

    [[nodiscard]] qreal coherence() const;
    void setCoherence(qreal coherence);

    [[nodiscard]] qreal noiseScale() const;
    void setNoiseScale(qreal noiseScale);

    [[nodiscard]] qreal life() const;
    void setLife(qreal life);

    [[nodiscard]] qreal settle() const;
    void setSettle(qreal settle);

    [[nodiscard]] qreal clusterBreath() const;
    void setClusterBreath(qreal clusterBreath);

    [[nodiscard]] bool added() const;
    void setAdded(bool added);

    [[nodiscard]] qreal burst() const;
    void setBurst(qreal burst);

    [[nodiscard]] qreal pulse() const;
    void setPulse(qreal pulse);

    [[nodiscard]] qreal squeeze() const;
    void setSqueeze(qreal squeeze);

    [[nodiscard]] qreal stretch() const;
    void setStretch(qreal stretch);

    [[nodiscard]] qreal gather() const;
    void setGather(qreal gather);

    [[nodiscard]] qreal secondary() const;
    void setSecondary(qreal secondary);

    [[nodiscard]] qreal secondaryCount() const;
    void setSecondaryCount(qreal secondaryCount);

    [[nodiscard]] qreal secondaryEpoch() const;
    void setSecondaryEpoch(qreal secondaryEpoch);

    [[nodiscard]] bool heart() const;
    void setHeart(bool heart);

    [[nodiscard]] bool veiled() const;
    void setVeiled(bool veiled);

    [[nodiscard]] qreal brightness() const;
    void setBrightness(qreal brightness);

    [[nodiscard]] qreal flow() const;
    void setFlow(qreal flow);

    [[nodiscard]] qreal turbulence() const;
    void setTurbulence(qreal turbulence);

    [[nodiscard]] qreal detail() const;
    void setDetail(qreal detail);

    [[nodiscard]] qreal travelled() const;
    void setTravelled(qreal travelled);

    [[nodiscard]] QPointF core() const;
    void setCore(const QPointF& core);

    [[nodiscard]] QColor color() const;
    void setColor(const QColor& color);

    [[nodiscard]] QColor colorTo() const;
    void setColorTo(const QColor& colorTo);

    [[nodiscard]] bool gradient() const;
    void setGradient(bool gradient);

    [[nodiscard]] qreal stepMs() const;
    void setStepMs(qreal stepMs);

    [[nodiscard]] QString dumpStateTo() const;
    void setDumpStateTo(const QString& dumpStateTo);

    [[nodiscard]] QString dumpTrailsTo() const;
    void setDumpTrailsTo(const QString& dumpTrailsTo);

    [[nodiscard]] bool drawable() const;

    // Said by the renderer, which is the only thing that knows what the
    // graphics device can do. It is called from the render thread.
    void setDrawable(bool drawable);

signals:
    void shapeChanged();
    void lookChanged();
    void movedChanged();
    void drawableChanged();

protected:
    QQuickRhiItemRenderer* createRenderer() override;

private:
    int m_count = 1024;
    int m_trailLength = 48;

    qreal m_strength = 0.3;
    qreal m_lineWidth = 0.0011;

    qreal m_taper = 0.85;
    qreal m_fallOff = 1.0;
    qreal m_depth = 0.0;

    qreal m_emission = 0.55;
    qreal m_coherence = 0.9;
    qreal m_noiseScale = 14.0;
    qreal m_life = 3.0;

    qreal m_settle = 0.0;
    qreal m_clusterBreath = 0.0;
    bool m_added = true;
    qreal m_stepMs = 0.0;
    QString m_dumpStateTo;
    QString m_dumpTrailsTo;

    qreal m_burst = 0.0;
    qreal m_pulse = 0.0;
    qreal m_squeeze = 0.0;
    qreal m_stretch = 0.0;
    qreal m_gather = 0.0;
    qreal m_secondary = 0.0;
    qreal m_secondaryCount = 3.0;
    qreal m_secondaryEpoch = 0.0;
    bool m_heart = false;
    bool m_veiled = false;
    qreal m_brightness = 1.0;
    qreal m_flow = 0.0;
    qreal m_turbulence = 0.0;
    qreal m_detail = 0.0;
    qreal m_travelled = 0.0;
    QPointF m_core;

    QColor m_color{Qt::white};
    QColor m_colorTo{Qt::white};
    bool m_gradient = false;

    bool m_drawable = false;
};

}  // namespace lw::view
