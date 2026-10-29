#include "style/style_model.h"

#include "style/path_points.h"
#include "style/property_schema.h"
#include "style/style_migration.h"

#include <QColor>
#include <QList>
#include <QPointF>

#include <algorithm>
#include <cmath>

namespace lw::style {
namespace {

// Often enough to look continuous, and the one clock the scene has. It runs
// only while something is actually being carried by the music.
constexpr int kTickMs = 16;

// A step this long or longer is a machine that was busy elsewhere; the
// scene catches up rather than leaping.
constexpr int kLongestStepMs = 100;

// How long a row of bars takes to turn once through the wheel when it was
// asked to. Minutes rather than seconds: this is a wallpaper.
constexpr qreal kColourTurnSeconds = 120.0;

}  // namespace

// The settings a set of strings is made of, as the document has them this
// instant: a reaction may be moving any of them.
namespace {

[[nodiscard]] StringSettings settingsFrom(const QVariantMap& values) {
    StringSettings settings;
    settings.count = std::clamp(values.value(QStringLiteral("count")).toInt(), 1, 6);
    settings.waves = values.value(QStringLiteral("waves")).toReal();
    settings.amplitude = values.value(QStringLiteral("amplitude")).toReal();
    settings.mode = stringModeFromName(values.value(QStringLiteral("stringMode")).toString());
    settings.source = waveSourceFromName(values.value(QStringLiteral("audioSource")).toString());
    return settings;
}

// The colour of one string of a set.
//
// Calm is the colour chosen and two soft neighbours of it, which is what
// makes a set read as one object rather than three. The other two are for
// somebody who wants to be seen.
[[nodiscard]] QColor colourOf(const QVariantMap& values, int index, int count) {
    const QColor base = values.value(QStringLiteral("color")).value<QColor>();
    const qreal shift = values.value(QStringLiteral("hueShift")).toReal();
    const QString mode = values.value(QStringLiteral("colorMode")).toString();

    const qreal place = count > 1 ? static_cast<qreal>(index) / (count - 1) : 0.0;

    qreal hue = base.hslHueF() < 0.0 ? 0.0 : base.hslHueF();
    qreal saturation = base.hslSaturationF();
    const qreal lightness = base.lightnessF();

    if (mode == QLatin1String("rainbow")) {
        hue = place;
        saturation = std::max<qreal>(saturation, 0.55);
    } else if (mode != QLatin1String("single")) {
        // Calm: a sixth of the wheel either side of the colour chosen, and
        // softened, so the three of them sit together.
        hue += (place - 0.5) * 0.16;
        saturation = std::clamp<qreal>(saturation * 0.72, 0.0, 1.0);
    }

    hue = std::fmod(hue + shift + 1.0, 1.0);

    QColor made;
    made.setHslF(hue, saturation, lightness, base.alphaF());
    return made;
}

}  // namespace

// Makes sure every set of strings in the scene exists and is the size it
// says it is, so that a scene nobody has played yet still has strings to
// draw: straight ones.
void StyleModel::configureStrings() {
    QStringList wanted;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kStringsType)) {
            continue;
        }

        wanted.append(layer.id);
        m_strings[layer.id].configure(settingsFrom(m_engine.resolved(layer.id)));
    }

    // A set that is no longer in the scene is a set nothing will ask about
    // again.
    for (const QString& id : m_strings.keys()) {
        if (!wanted.contains(id)) {
            m_strings.remove(id);
        }
    }

    QStringList turning;
    QStringList rows;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type == QString::fromUtf8(kRecordType)) {
            turning.append(layer.id);
        }
        if (layer.type == QString::fromUtf8(kSpectrumType)) {
            rows.append(layer.id);
        }
    }

    for (const QString& id : m_records.keys()) {
        if (!turning.contains(id)) {
            m_records.remove(id);
        }
    }

    for (const QString& id : m_spectra.keys()) {
        if (!rows.contains(id)) {
            m_spectra.remove(id);
        }
    }
}

// Makes sure every row of bars in the scene exists and is the size it says
// it is, so that a scene nobody has played anything to still has bars to
// draw: bars at rest.
void StyleModel::configureSpectra() {
    QStringList wanted;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kSpectrumType)) {
            continue;
        }

        const QVariantMap values = m_engine.resolved(layer.id);

        SpectrumSettings settings;
        settings.count = values.value(QStringLiteral("bars")).toInt();
        settings.riseMs = values.value(QStringLiteral("riseMs")).toInt();
        settings.fallMs = values.value(QStringLiteral("fallMs")).toInt();
        settings.peaks = values.value(QStringLiteral("peaks")).toBool();
        settings.mirrored = values.value(QStringLiteral("mirrored")).toBool();

        wanted.append(layer.id);
        m_spectra[layer.id].configure(settings);
    }

    for (const QString& id : m_spectra.keys()) {
        if (!wanted.contains(id)) {
            m_spectra.remove(id);
        }
    }
}

StyleModel::StyleModel(QObject* parent) : QObject(parent), m_document(StyleDocument::defaults()) {
    m_tick.setInterval(kTickMs);
    connect(&m_tick, &QTimer::timeout, this, &StyleModel::tick);

    m_engine.setDocument(m_document);
    rebuild();
}

const StyleDocument& StyleModel::document() const {
    return m_document;
}

void StyleModel::setDocument(const StyleDocument& document) {
    if (m_document == document) {
        return;
    }

    m_document = document;
    m_engine.setDocument(m_document);
    configureStrings();
    configureSpectra();

    m_wordsReact = !m_document.reactions(QString::fromUtf8(kLyricsLayerId)).isEmpty() ||
                   !m_document.reactions(QString::fromUtf8(kBackgroundLayerId)).isEmpty();

    rebuild();
    considerTicking();

    emit changed();
    emit elementsChanged();
}

void StyleModel::setFromJson(const QJsonObject& object) {
    // An empty object is what a view sees before the application has said
    // anything, and the defaults are the right thing to draw then.
    if (object.isEmpty()) {
        resetToDefaults();
        return;
    }

    setDocument(readStyleOrLegacy(object));
}

void StyleModel::resetToDefaults() {
    setDocument(StyleDocument::defaults());
}

void StyleModel::setRhythmSource(core::IRhythmSource* source) {
    if (m_rhythm == source) {
        return;
    }

    if (m_rhythm != nullptr) {
        disconnect(m_rhythm, nullptr, this, nullptr);
    }

    m_rhythm = source;

    if (m_rhythm != nullptr) {
        // Only to know whether to run, never to draw: the scene reads the
        // frame on its own clock so that it moves at the rate a screen is
        // drawn at rather than the rate audio arrives at.
        connect(m_rhythm, &core::IRhythmSource::activeChanged, this, [this] { considerTicking(); });
    }

    considerTicking();
}

QString StyleModel::name() const {
    return m_document.name();
}

QVariantMap StyleModel::layers() const {
    QVariantMap all;

    for (const StyleLayer& layer : m_document.layers()) {
        QVariantMap values = m_engine.resolved(layer.id);

        // Alongside the properties, so that QML can ask whether a layer is
        // on without a second lookup.
        values.insert(QStringLiteral("enabled"), layer.enabled);
        values.insert(QStringLiteral("type"), layer.type);

        all.insert(layer.id, values);
    }

    return all;
}

QVariantMap StyleModel::lyrics() const {
    return layers().value(QString::fromUtf8(kLyricsLayerId)).toMap();
}

QVariantMap StyleModel::background() const {
    return layers().value(QString::fromUtf8(kBackgroundLayerId)).toMap();
}

QVariantList StyleModel::elements() const {
    return m_elements;
}

QAbstractItemModel* StyleModel::scene() {
    return &m_scene;
}

QVariantMap StyleModel::recordPlace() const {
    QVariantMap where;
    where.insert(QStringLiteral("present"), false);

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kRecordType) || !layer.enabled) {
            continue;
        }

        const QVariantMap values = m_document.resolved(layer.id);

        where.insert(QStringLiteral("present"), true);
        where.insert(QStringLiteral("x"), values.value(QStringLiteral("x")));
        where.insert(QStringLiteral("y"), values.value(QStringLiteral("y")));
        where.insert(QStringLiteral("size"), values.value(QStringLiteral("size")));
        where.insert(QStringLiteral("id"), layer.id);
        break;
    }

    return where;
}

bool StyleModel::isReacting() const {
    return m_document.followsTheMusic();
}

bool StyleModel::areStringsAtRest() const {
    for (const WaveStrings& strings : m_strings) {
        if (!strings.isAtRest()) {
            return false;
        }
    }

    return true;
}

bool StyleModel::isPlaying() const {
    return m_playing;
}

void StyleModel::setPlaying(bool playing) {
    if (m_playing == playing) {
        return;
    }

    m_playing = playing;
    emit playingChanged();

    considerTicking();
}

bool StyleModel::isMoving() const {
    return m_moving;
}

QVariant StyleModel::value(const QString& layerId, const QString& key) const {
    return m_document.value(layerId, key);
}

void StyleModel::advance(qreal elapsedMs) {
    // Something is drawing this scene frame by frame, so the timer has
    // nothing left to do.
    m_drivenByFrames = true;
    if (m_tick.isActive()) {
        m_tick.stop();
    }

    m_owedMs = qBound<qreal>(0.0, m_owedMs + elapsedMs, kLongestStepMs);

    const int whole = static_cast<int>(m_owedMs);
    if (whole <= 0) {
        return;
    }

    m_owedMs -= whole;

    step(whole);
    considerTicking();
}

void StyleModel::step(int elapsedMs) {
    const int taken = qBound(0, elapsedMs, kLongestStepMs);
    if (taken == 0) {
        return;
    }

    const bool listening = m_rhythm != nullptr && m_rhythm->isActive();
    const core::RhythmFrame frame = m_rhythm == nullptr ? core::RhythmFrame{} : m_rhythm->frame();

    m_engine.advance(frame, listening, taken);
    advanceStrings(frame, listening, taken);
    advanceSpectra(frame, listening, taken);
    advanceRecords(taken);

    // The scene's own clock, which is what carries a wave along a path. It
    // stands still when the scene does.
    m_sceneTimeMs += taken;

    rebuild();
    emit elementsChanged();

    // The whole view is only told when the words or the backdrop are the
    // things moving: everything else is drawn from the element list, and
    // telling the view would make it lay the lyrics out again sixty times
    // a second for nothing.
    if (m_wordsReact) {
        emit changed();
    }
}

void StyleModel::considerTicking() {
    const bool listening = m_rhythm != nullptr && m_rhythm->isActive();

    // Kept running while something is still letting go, so a scene settles
    // instead of freezing where the music left it.
    //
    // Two reasons for a scene to move, and they are different questions.
    // Something bound to the music moves while the music is heard; a record
    // turns while a song is playing, whatever is coming out of the speakers.
    const bool followsMusic = isReacting() && (listening || !m_engine.atRest() ||
                                               !areStringsAtRest() || !areSpectraAtRest());
    const bool turning = m_document.movesWithPlayback() && (m_playing || !areRecordsAtRest());

    const bool wanted = followsMusic || turning;

    // The timer is the fallback for a scene nobody is drawing frame by
    // frame. Where something is, this is only the record of whether the
    // scene is moving, which is what tells it to keep drawing.
    const bool byTimer = wanted && !m_drivenByFrames;

    if (byTimer != m_tick.isActive()) {
        if (byTimer) {
            m_since.start();
            m_tick.start();
        } else {
            m_tick.stop();
        }
    }

    if (m_moving != wanted) {
        m_moving = wanted;
        emit movingChanged();
    }
}

void StyleModel::tick() {
    const int elapsed = m_since.isValid() ? static_cast<int>(m_since.restart()) : kTickMs;
    step(elapsed);

    // Whether there is any reason to carry on.
    considerTicking();
}

void StyleModel::advanceStrings(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kStringsType)) {
            continue;
        }

        WaveStrings& strings = m_strings[layer.id];
        strings.configure(settingsFrom(m_engine.resolved(layer.id)));
        strings.advance(frame, active, elapsedMs);
    }
}

void StyleModel::advanceSpectra(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kSpectrumType)) {
            continue;
        }

        const QVariantMap values = m_engine.resolved(layer.id);

        SpectrumSettings settings;
        settings.count = values.value(QStringLiteral("bars")).toInt();
        settings.riseMs = values.value(QStringLiteral("riseMs")).toInt();
        settings.fallMs = values.value(QStringLiteral("fallMs")).toInt();
        settings.peaks = values.value(QStringLiteral("peaks")).toBool();
        settings.mirrored = values.value(QStringLiteral("mirrored")).toBool();

        SpectrumBars& bars = m_spectra[layer.id];
        bars.configure(settings);
        bars.advance(frame, active && layer.enabled, elapsedMs);
    }
}

bool StyleModel::areSpectraAtRest() const {
    for (const SpectrumBars& bars : m_spectra) {
        if (!bars.isAtRest()) {
            return false;
        }
    }

    return true;
}

void StyleModel::advanceRecords(int elapsedMs) {
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kRecordType)) {
            continue;
        }

        SpinSettings settings;
        settings.turnsPerMinute =
            m_engine.resolved(layer.id).value(QStringLiteral("turnsPerMinute")).toReal();

        SpinningRecord& record = m_records[layer.id];
        record.configure(settings);
        record.advance(m_playing && layer.enabled, elapsedMs);
    }
}

bool StyleModel::areRecordsAtRest() const {
    for (const SpinningRecord& record : m_records) {
        if (!record.isAtRest()) {
            return false;
        }
    }

    return true;
}

QVariantList StyleModel::stateOfStrings(const QString& layerId, const QVariantMap& values) const {
    QVariantList states;

    const auto found = m_strings.constFind(layerId);
    if (found == m_strings.constEnd()) {
        return states;
    }

    const WaveStrings& strings = found.value();
    const int count = strings.settings().count;

    for (int index = 0; index < count; ++index) {
        QVariantMap state;

        // The same wave for all of them: how far this one swings, how faint
        // it is, and where the two waves have travelled to.
        state.insert(QStringLiteral("amplitude"), strings.amplitudeOf(index));
        state.insert(QStringLiteral("fade"), strings.fadeOf(index));
        state.insert(QStringLiteral("phaseOne"), strings.phaseOne());
        state.insert(QStringLiteral("phaseTwo"), strings.phaseTwo());
        state.insert(QStringLiteral("energy"), strings.energyOf(index));
        state.insert(QStringLiteral("color"), colourOf(values, index, count));

        states.append(state);
    }

    return states;
}

void StyleModel::rebuild() {
    QVariantList drawn;

    const QString lyricsId = QString::fromUtf8(kLyricsLayerId);
    bool beforeTheWords = true;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.id == lyricsId) {
            beforeTheWords = false;
            continue;
        }

        // The backdrop is drawn by the view itself, as it always was.
        if (layer.id == QString::fromUtf8(kBackgroundLayerId)) {
            continue;
        }

        QVariantMap element = m_engine.resolved(layer.id);
        element.insert(QStringLiteral("id"), layer.id);
        element.insert(QStringLiteral("type"), layer.type);
        element.insert(QStringLiteral("enabled"), layer.enabled);
        element.insert(QStringLiteral("behindTheWords"), beforeTheWords);

        if (layer.type == QString::fromUtf8(kPathType)) {
            const QList<QPointF> points =
                parsePoints(element.value(QStringLiteral("points")).toString());

            const qreal amount = element.value(QStringLiteral("wobble")).toReal();
            const qreal waves = element.value(QStringLiteral("wobbleWaves")).toReal();
            const qreal speed = element.value(QStringLiteral("wobbleSpeed")).toReal();
            const bool closed = element.value(QStringLiteral("closed")).toBool();

            // Where the wave has got to. One turn a second at a speed of
            // one, which is slow enough to watch and fast enough to feel.
            const qreal phase = m_sceneTimeMs / 1000.0 * speed;

            QVariantList drawnPoints;
            for (const QPointF& point : wobbled(points, amount, waves, phase, closed)) {
                drawnPoints.append(point);
            }

            element.insert(QStringLiteral("drawnPoints"), drawnPoints);
        }

        if (layer.type == QString::fromUtf8(kSpectrumType)) {
            const auto found = m_spectra.constFind(layer.id);

            // How tall each bar is and where its mark rests, as two plain
            // lists: a hundred and twenty-eight bars sixty times a second
            // is no place for a map apiece.
            QList<qreal> levels;
            QList<qreal> peaks;

            if (found != m_spectra.constEnd()) {
                const int bars = found.value().settings().count;
                levels.reserve(bars);
                peaks.reserve(bars);

                for (int bar = 0; bar < bars; ++bar) {
                    levels.append(found.value().heightOf(bar));
                    peaks.append(found.value().peakOf(bar));
                }
            }

            element.insert(QStringLiteral("levels"), QVariant::fromValue(levels));
            element.insert(QStringLiteral("peakAt"), QVariant::fromValue(peaks));

            if (element.value(QStringLiteral("cycleColors")).toBool()) {
                // Round the wheel on the scene's own clock, which only runs
                // while something is playing. Slow: a full turn takes about
                // two minutes.
                const qreal turned = std::fmod(m_sceneTimeMs / 1000.0 / kColourTurnSeconds, 1.0);

                element.insert(
                    QStringLiteral("hueShift"),
                    std::fmod(element.value(QStringLiteral("hueShift")).toReal() + turned, 1.0));
            }
        }

        if (layer.type == QString::fromUtf8(kRecordType)) {
            const auto found = m_records.constFind(layer.id);

            // Where it has turned to and how fast it is going, which is all
            // the drawing needs: a record is the same picture at every
            // angle.
            element.insert(QStringLiteral("angle"),
                           found == m_records.constEnd() ? 0.0 : found.value().angleDegrees());
            element.insert(QStringLiteral("spin"),
                           found == m_records.constEnd() ? 0.0 : found.value().speed());
        }

        if (layer.type == QString::fromUtf8(kStringsType)) {
            // What each string is carrying, for whoever draws the curve.
            // The curve itself is not worked out here: it is thousands of
            // points a second, and the thing drawing it knows how many it
            // needs.
            element.insert(QStringLiteral("strings"), stateOfStrings(layer.id, element));
        }

        drawn.append(element);
    }

    m_elements = drawn;

    // And the same thing as rows, which is what the view draws from: the
    // same scene with different numbers in it leaves everything it built
    // where it is.
    m_scene.setElements(m_elements);
}

}  // namespace lw::style
