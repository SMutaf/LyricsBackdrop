#include "style/style_model.h"

#include "style/path_points.h"
#include "style/property_schema.h"
#include "style/style_migration.h"

#include <QColor>
#include <QList>
#include <QPointF>
#include <QVector4D>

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

// The soonest a hit may step the scene after its last step. Two steps a
// millisecond apart are the same picture twice.
constexpr int kEarliestStepMs = 4;

// How long a row of bars takes to turn once through the wheel when it was
// asked to. Minutes rather than seconds: this is a wallpaper.
constexpr qreal kColourTurnSeconds = 120.0;

// The kinds that are a row of bars measured from the spectrum: the row
// itself, and the device whose board of lamps it lights.
[[nodiscard]] bool isRowOfBars(const QString& type) {
    return type == QString::fromUtf8(kSpectrumType) || type == QString::fromUtf8(kSpectrumDeviceType);
}

}  // namespace

// The settings a set of strings is made of, as the document has them this
// instant: a reaction may be moving any of them.
namespace {

[[nodiscard]] StringSettings settingsFrom(const QVariantMap& values) {
    StringSettings settings;
    settings.count = std::clamp(values.value(QStringLiteral("count")).toInt(), 1, 6);
    settings.waves = values.value(QStringLiteral("waves")).toReal();
    settings.amplitude = values.value(QStringLiteral("amplitude")).toReal();
    settings.maxHeight = values.value(QStringLiteral("maxHeight")).toReal();
    settings.mode = stringModeFromName(values.value(QStringLiteral("stringMode")).toString());
    settings.source = waveSourceFromName(values.value(QStringLiteral("audioSource")).toString());
    settings.releaseMs = values.value(QStringLiteral("releaseMs"), settings.releaseMs).toInt();
    settings.spreadMs = values.value(QStringLiteral("spreadMs"), settings.spreadMs).toInt();
    settings.smoothness = values.value(QStringLiteral("smoothness"), settings.smoothness).toReal();
    settings.flow = values.value(QStringLiteral("flow"), settings.flow).toReal();
    return settings;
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
        if (isRowOfBars(layer.type)) {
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
        if (!isRowOfBars(layer.type)) {
            continue;
        }

        const QVariantMap values = m_engine.resolved(layer.id);

        SpectrumSettings settings;
        settings.count = values.value(QStringLiteral("bars")).toInt();
        settings.riseMs = values.value(QStringLiteral("riseMs")).toInt();
        settings.fallMs = values.value(QStringLiteral("fallMs")).toInt();
        settings.peaks = values.value(QStringLiteral("peaks")).toBool();
        settings.mirrored = values.value(QStringLiteral("mirrored")).toBool();
        settings.smoothness = values.value(QStringLiteral("smoothness")).toReal();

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

    // To the millisecond. A coarse timer on Windows may fire anywhere in a
    // window several milliseconds wide, and that wobble lands on every beat.
    m_tick.setTimerType(Qt::PreciseTimer);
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

        // Except when something has just landed: then the scene steps at
        // once rather than waiting up to a whole tick for its clock. A hit
        // is the one moment where being late shows.
        connect(m_rhythm, &core::IRhythmSource::hit, this, [this] {
            if (m_tick.isActive() && m_since.isValid() && m_since.elapsed() >= kEarliestStepMs) {
                tick();
                m_tick.start();
            }
        });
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

        // How far the record is out of its sleeve, because the whole
        // composition is wider than the sleeve and whatever grabs hold of
        // it needs to know by how much.
        where.insert(QStringLiteral("slideOut"), values.value(QStringLiteral("slideOut")));

        // Whether it wants the album art blurred behind the whole screen.
        // The view draws that rather than the scene does: a record may be
        // in front of the words, and a backdrop in front of the words is a
        // backdrop over the words.
        where.insert(QStringLiteral("backdrop"), values.value(QStringLiteral("backdrop")));
        where.insert(QStringLiteral("id"), layer.id);
        return where;
    }

    // With no record, a spectrum device is the thing to drag and size: by
    // its middle and its height, and 2.8 times as wide as that, which is
    // what a record pulled 1.8 of the way out of its sleeve measures.
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kSpectrumDeviceType) || !layer.enabled) {
            continue;
        }

        const QVariantMap values = m_document.resolved(layer.id);

        where.insert(QStringLiteral("present"), true);
        where.insert(QStringLiteral("x"), values.value(QStringLiteral("x")));
        where.insert(QStringLiteral("y"), values.value(QStringLiteral("y")));
        where.insert(QStringLiteral("size"), values.value(QStringLiteral("size")));
        where.insert(QStringLiteral("slideOut"), 1.8);
        where.insert(QStringLiteral("backdrop"), false);
        where.insert(QStringLiteral("id"), layer.id);
        return where;
    }

    // With no record, a shader that can be put anywhere -- the
    // cover lens, which draws itself where it is put, or the orb, drawn in
    // a square of its own -- is the thing in the scene to drag and size, in
    // the same terms: where its middle is, and how big across its height.
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kShadertoyType) || !layer.enabled) {
            continue;
        }

        const QVariantMap values = m_document.resolved(layer.id);
        const QStringList features =
            values.value(QStringLiteral("features")).toString().split(QLatin1Char(','));
        bool placed = false;
        for (const QString& feature : features) {
            placed = placed || feature.trimmed() == QStringLiteral("place") ||
                     feature.trimmed() == QStringLiteral("box");
        }
        if (!placed) {
            continue;
        }

        where.insert(QStringLiteral("present"), true);
        where.insert(QStringLiteral("x"), values.value(QStringLiteral("x")));
        where.insert(QStringLiteral("y"), values.value(QStringLiteral("y")));
        where.insert(QStringLiteral("size"), values.value(QStringLiteral("size")));
        where.insert(QStringLiteral("slideOut"), 0.0);
        where.insert(QStringLiteral("backdrop"), false);
        where.insert(QStringLiteral("id"), layer.id);
        break;
    }

    return where;
}

QVariantList StyleModel::places() const {
    QVariantList found;

    for (const StyleLayer& layer : m_document.layers()) {
        if (!layer.enabled) {
            continue;
        }

        const QVariantMap values = m_document.resolved(layer.id);
        const auto number = [&values](const char* key) {
            return values.value(QString::fromLatin1(key)).toReal();
        };
        const auto is = [&layer](const char* type) { return layer.type == QString::fromUtf8(type); };

        // How wide it is as shares of the screen's height and of its width,
        // whichever it is measured by, and how tall of its height.
        qreal acrossOfHeight = 0.0;
        qreal acrossOfWidth = 0.0;
        qreal down = 0.0;

        // It stands on the place it is given rather than having its middle
        // there; it runs the whole way across, so only goes up and down; and
        // it is placed from the middle of the screen.
        bool stands = false;
        bool upAndDown = false;
        bool fromTheMiddle = false;

        if (is(kRecordType)) {
            // The record out of its sleeve makes the whole of it wider.
            down = number("size");
            acrossOfHeight = down * (1.0 + number("slideOut"));
        } else if (is(kSpectrumDeviceType)) {
            down = number("size");
            acrossOfHeight = down * 2.8;
        } else if (is(kPixelHeartType)) {
            down = number("size");
            acrossOfHeight = down * 1.1;
        } else if (is(kShadertoyType)) {
            const QStringList features =
                values.value(QStringLiteral("features")).toString().remove(QLatin1Char(' ')).split(QLatin1Char(','));
            // One that runs the whole way across only goes up and down.
            if (features.contains(QStringLiteral("across"))) {
                down = number("size");
                acrossOfWidth = 1.0;
                upAndDown = true;
            // A shader that covers the screen stays where it is.
            } else if (!features.contains(QStringLiteral("place")) && !features.contains(QStringLiteral("box")) &&
                (!features.contains(QStringLiteral("custom")) ||
                 values.value(QStringLiteral("fillScreen")).toBool())) {
                continue;
            } else {
                down = number("size");
                acrossOfHeight = down;
            }
        } else if (is(kInkType)) {
            // The sheet covers the screen; what is moved is the knot the
            // strands grow from.
            down = 0.45;
            acrossOfHeight = 0.45;
            fromTheMiddle = true;
        } else if (is(kStringsType)) {
            down = std::max(0.08, number("maxHeight") + number("gap") * (number("count") - 1.0));
            acrossOfWidth = number("width");
            upAndDown = true;
        } else if (is(kSpectrumType)) {
            down = number("height");
            acrossOfWidth = std::max(0.0, 1.0 - 2.0 * number("sideMargin"));
            stands = true;
            upAndDown = acrossOfWidth > 0.98;
        } else if (is(kCircleType) || is(kRingType) || is(kParticlesType)) {
            down = number("radius") * 2.0;
            acrossOfHeight = down;
        } else if (is(kRectangleType) || is(kImageType)) {
            down = number("height");
            acrossOfWidth = number("width");
        } else {
            continue;
        }

        const qreal base = fromTheMiddle ? 0.5 : 0.0;
        const QString keyX = fromTheMiddle ? QStringLiteral("coreX") : QStringLiteral("x");
        const QString keyY = fromTheMiddle ? QStringLiteral("coreY") : QStringLiteral("y");

        found.append(QVariantMap{
            {QStringLiteral("id"), layer.id},
            {QStringLiteral("keyX"), upAndDown ? QString{} : keyX},
            {QStringLiteral("keyY"), keyY},
            {QStringLiteral("base"), base},
            {QStringLiteral("x"), values.value(keyX).toReal() + base},
            {QStringLiteral("y"), values.value(keyY).toReal() + base},
            {QStringLiteral("acrossOfHeight"), acrossOfHeight},
            {QStringLiteral("acrossOfWidth"), acrossOfWidth},
            {QStringLiteral("down"), down},
            {QStringLiteral("stands"), stands},
        });
    }

    return found;
}

QString StyleModel::sceneStacking() const {
    QString found;
    for (const StyleLayer& layer : m_document.layers()) {
        const QString stacking = m_document.value(layer.id, QStringLiteral("stacking")).toString();
        if (stacking == QStringLiteral("front") || found.isEmpty() ||
            (stacking == QStringLiteral("middle") && found != QStringLiteral("front"))) {
            found = stacking.isEmpty() ? found : stacking;
        }
    }
    return found;
}

QVariantMap StyleModel::bloom() const {
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kBloomType) || !layer.enabled) {
            continue;
        }

        QVariantMap values = m_engine.resolved(layer.id);
        values.insert(QStringLiteral("present"), true);
        return values;
    }

    return {{QStringLiteral("present"), false}};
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
    advanceRings(frame, listening, taken);
    advanceInk(frame, listening, taken);
    advanceLights(frame, listening, taken);
    advanceHearts(frame, listening, taken);
    advanceShadertoys(frame, listening, taken);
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

bool StyleModel::isResting() const {
    return m_resting;
}

void StyleModel::setResting(bool resting) {
    if (m_resting == resting) {
        return;
    }

    m_resting = resting;
    emit restingChanged();
    considerTicking();
}

void StyleModel::considerTicking() {
    const bool listening = m_rhythm != nullptr && m_rhythm->isActive();

    // Nobody drawing it: nothing to step, whatever the music is doing.
    if (m_resting) {
        m_tick.stop();
        if (m_moving) {
            m_moving = false;
            emit movingChanged();
        }
        return;
    }

    // Kept running while something is still letting go, so a scene settles
    // instead of freezing where the music left it.
    //
    // Two reasons for a scene to move, and they are different questions.
    // Something bound to the music moves while the music is heard; a record
    // turns while a song is playing, whatever is coming out of the speakers.
    //
    // The ink has to be asked as well, and for a long time it was not.
    // Everything else in a scene can stop the instant the music does; the
    // ink has somewhere to go first -- it draws itself into a cluster over
    // a few seconds -- and a scene that stopped drawing as the song paused
    // left it frozen in mid-air with the filaments visibly on their way
    // somewhere. The settle it had been given never once ran.
    const bool followsMusic =
        isReacting() && (listening || !m_engine.atRest() || !areStringsAtRest() ||
                         !areSpectraAtRest() || !areRingsAtRest() || !isInkAtRest() ||
                         !areLightsAtRest() || !areHeartsAtRest() || !areShadertoysAtRest());
    const bool turning = m_document.movesWithPlayback() && (m_playing || !areRecordsAtRest());

    // And what moves whatever the music does: a shader flowing, a ring of
    // smoke breathing. Stopped with the song, they froze mid-movement.
    const bool wanted = followsMusic || turning || m_document.movesOnItsOwn();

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

namespace {

// What a ring was asked for, as the engine reads it.
[[nodiscard]] RingSettings ringSettingsFrom(const QVariantMap& values) {
    RingSettings settings;
    settings.quality = ringQualityFromName(values.value(QStringLiteral("quality")).toString());
    settings.radius = values.value(QStringLiteral("radius")).toReal();
    settings.spread = values.value(QStringLiteral("band")).toReal();
    settings.drift = values.value(QStringLiteral("wander")).toReal();
    settings.swirl = values.value(QStringLiteral("swirl")).toReal();
    settings.beat = values.value(QStringLiteral("beat")).toReal();

    return settings;
}

}  // namespace

void StyleModel::advanceInk(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    QStringList wanted;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kInkType)) {
            continue;
        }

        const QVariantMap values = m_engine.resolved(layer.id);

        InkSettings settings;
        settings.quality = inkQualityFromName(values.value(QStringLiteral("quality")).toString());
        settings.coreX = values.value(QStringLiteral("coreX")).toReal();
        settings.coreY = values.value(QStringLiteral("coreY")).toReal();
        settings.burst = values.value(QStringLiteral("burst")).toReal();
        settings.turbulence = values.value(QStringLiteral("turbulence")).toReal();
        settings.coreDrift = values.value(QStringLiteral("coreDrift")).toReal();
        settings.life = values.value(QStringLiteral("life")).toReal();
        settings.flowSpeed = values.value(QStringLiteral("flowSpeed")).toReal();
        settings.emission = values.value(QStringLiteral("emission")).toReal();
        settings.coherence = values.value(QStringLiteral("coherence")).toReal();
        settings.secondary = values.value(QStringLiteral("secondaryBursts")).toBool();
        settings.secondaryCount = values.value(QStringLiteral("secondaryCount")).toReal();
        settings.secondaryStrength = values.value(QStringLiteral("secondaryStrength")).toReal();
        settings.secondaryFrom = values.value(QStringLiteral("secondaryFrom")).toReal();

        wanted.append(layer.id);

        InkFlow& flow = m_ink[layer.id];
        flow.configure(settings);
        flow.advance(frame, active && layer.enabled, elapsedMs);
    }

    for (const QString& id : m_ink.keys()) {
        if (!wanted.contains(id)) {
            m_ink.remove(id);
        }
    }
}

bool StyleModel::isInkAtRest() const {
    for (const InkFlow& flow : m_ink) {
        if (!flow.isAtRest()) {
            return false;
        }
    }

    return true;
}

void StyleModel::advanceRings(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kParticlesType)) {
            continue;
        }

        ParticleRing& ring = m_rings[layer.id];
        ring.configure(ringSettingsFrom(m_engine.resolved(layer.id)));
        ring.advance(frame, active && layer.enabled, elapsedMs);
    }

    // A ring that is no longer in the scene is a ring nothing will ask
    // about again.
    QStringList wanted;
    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type == QString::fromUtf8(kParticlesType)) {
            wanted.append(layer.id);
        }
    }

    for (const QString& id : m_rings.keys()) {
        if (!wanted.contains(id)) {
            m_rings.remove(id);
        }
    }
}

namespace {

// What a rig was asked for, as the engine reads it.
[[nodiscard]] LightSettings lightSettingsFrom(const QVariantMap& values) {
    LightSettings settings;
    settings.beams = std::clamp(values.value(QStringLiteral("beams")).toInt(),
                                1,
                                ConcertLights::kMostBeams);
    settings.sweepSpeed = values.value(QStringLiteral("sweepSpeed")).toReal();
    settings.flashes = values.value(QStringLiteral("flashes")).toBool();
    settings.flashStrength = values.value(QStringLiteral("flashStrength")).toReal();
    settings.palette = lightPaletteFromName(values.value(QStringLiteral("palette")).toString());
    settings.followSpot = values.value(QStringLiteral("followSpot")).toBool();

    const QColor mono = values.value(QStringLiteral("color")).value<QColor>();
    if (mono.isValid()) {
        settings.monoColor = mono;
    }

    return settings;
}

}  // namespace

void StyleModel::advanceLights(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    QStringList wanted;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kLightsType)) {
            continue;
        }

        wanted.append(layer.id);

        ConcertLights& rig = m_lights[layer.id];
        rig.configure(lightSettingsFrom(m_engine.resolved(layer.id)));
        rig.advance(frame, active && layer.enabled, elapsedMs);
    }

    // A rig that is no longer in the scene is one nothing will ask about
    // again.
    for (const QString& id : m_lights.keys()) {
        if (!wanted.contains(id)) {
            m_lights.remove(id);
        }
    }
}

bool StyleModel::areLightsAtRest() const {
    for (const ConcertLights& rig : m_lights) {
        if (!rig.isAtRest()) {
            return false;
        }
    }

    return true;
}

namespace {

[[nodiscard]] PixelHeartSettings heartSettingsFrom(const QVariantMap& values) {
    PixelHeartSettings settings;
    if (values.contains(QStringLiteral("cells"))) {
        settings.cells = values.value(QStringLiteral("cells")).toInt();
    }
    if (values.contains(QStringLiteral("kick"))) {
        settings.kick = values.value(QStringLiteral("kick")).toReal();
    }
    if (values.contains(QStringLiteral("sparks"))) {
        settings.sparks = values.value(QStringLiteral("sparks")).toReal();
    }
    if (values.contains(QStringLiteral("fill"))) {
        settings.fill = values.value(QStringLiteral("fill")).toBool();
    }
    return settings;
}

}  // namespace

void StyleModel::advanceHearts(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    QStringList wanted;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kPixelHeartType)) {
            continue;
        }

        wanted.append(layer.id);

        PixelHeart& heart = m_hearts[layer.id];
        heart.configure(heartSettingsFrom(m_engine.resolved(layer.id)));
        heart.advance(frame, active && layer.enabled, elapsedMs);
    }

    for (const QString& id : m_hearts.keys()) {
        if (!wanted.contains(id)) {
            m_hearts.remove(id);
        }
    }
}

void StyleModel::advanceShadertoys(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    QStringList wanted;

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.type != QString::fromUtf8(kShadertoyType)) {
            continue;
        }

        wanted.append(layer.id);

        ShadertoyClock& clock = m_shadertoys[layer.id];
        const QVariantMap resolved = m_engine.resolved(layer.id);
        clock.setSpeed(resolved.value(QStringLiteral("speed")).toReal());
        clock.setFrameRate(resolved.value(QStringLiteral("fps")).toInt());
        // Its clock runs whether or not a song is playing: paused, a shader
        // goes on flowing, only without the music.
        clock.advance(frame, active && layer.enabled, layer.enabled, elapsedMs);
    }

    for (const QString& id : m_shadertoys.keys()) {
        if (!wanted.contains(id)) {
            m_shadertoys.remove(id);
        }
    }
}

bool StyleModel::areShadertoysAtRest() const {
    for (const ShadertoyClock& clock : m_shadertoys) {
        if (!clock.isAtRest()) {
            return false;
        }
    }

    return true;
}

bool StyleModel::areHeartsAtRest() const {
    for (const PixelHeart& heart : m_hearts) {
        if (!heart.isAtRest()) {
            return false;
        }
    }

    return true;
}

bool StyleModel::areRingsAtRest() const {
    for (const ParticleRing& ring : m_rings) {
        if (!ring.isAtRest()) {
            return false;
        }
    }

    return true;
}

void StyleModel::advanceSpectra(const core::RhythmFrame& frame, bool active, int elapsedMs) {
    for (const StyleLayer& layer : m_document.layers()) {
        if (!isRowOfBars(layer.type)) {
            continue;
        }

        const QVariantMap values = m_engine.resolved(layer.id);

        SpectrumSettings settings;
        settings.count = values.value(QStringLiteral("bars")).toInt();
        settings.riseMs = values.value(QStringLiteral("riseMs")).toInt();
        settings.fallMs = values.value(QStringLiteral("fallMs")).toInt();
        settings.peaks = values.value(QStringLiteral("peaks")).toBool();
        settings.mirrored = values.value(QStringLiteral("mirrored")).toBool();
        settings.smoothness = values.value(QStringLiteral("smoothness")).toReal();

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

QVariantList StyleModel::stateOfStrings(const QString& layerId) const {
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

        // The bell's own shape, which the two travelling waves above do not
        // describe: its outline and where its wave has drifted to.
        if (strings.settings().mode == StringMode::Bell) {
            QVariantList outline;
            outline.reserve(strings.outline().size());
            for (const qreal height : strings.outline()) {
                outline.append(height);
            }
            state.insert(QStringLiteral("outline"), outline);
            state.insert(QStringLiteral("carrier"), strings.carrierPhase());
        }

        states.append(state);
    }

    return states;
}

void StyleModel::rebuild() {
    QVariantList drawn;

    const QString lyricsId = QString::fromUtf8(kLyricsLayerId);

    for (const StyleLayer& layer : m_document.layers()) {
        if (layer.id == lyricsId) {
            continue;
        }

        // The backdrop is drawn by the view itself, as it always was, and
        // so is the bloom, which is a pass over the scene rather than a
        // thing in it.
        if (layer.id == QString::fromUtf8(kBackgroundLayerId) ||
            layer.type == QString::fromUtf8(kBloomType)) {
            continue;
        }

        QVariantMap element = m_engine.resolved(layer.id);
        element.insert(QStringLiteral("id"), layer.id);
        element.insert(QStringLiteral("type"), layer.type);
        element.insert(QStringLiteral("enabled"), layer.enabled);
        element.insert(QStringLiteral("behindTheWords"),
                       element.value(QStringLiteral("stacking")).toString() == QStringLiteral("back"));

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

        if (isRowOfBars(layer.type)) {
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

            // And the drums, for the look that lights up with them.
            if (element.value(QStringLiteral("look")).toString() == QStringLiteral("glass")) {
                const SpectrumBars row = found == m_spectra.constEnd() ? SpectrumBars{} : found.value();
                element.insert(QStringLiteral("drums"),
                               QVector4D(static_cast<float>(row.kicked()),
                                         static_cast<float>(row.sinceKickSeconds()),
                                         static_cast<float>(row.hat()),
                                         static_cast<float>(row.seconds())));
            }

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

        if (layer.type == QString::fromUtf8(kParticlesType)) {
            const auto found = m_rings.constFind(layer.id);

            // Four numbers for a ring of forty thousand: what the music has
            // done to it, and how far the wandering has travelled. Where any
            // one particle ends up is not worked out here and is not worked
            // out per frame at all.
            element.insert(QStringLiteral("swell"),
                           found == m_rings.constEnd() ? 0.0 : found.value().swell());
            element.insert(QStringLiteral("spreadNow"),
                           found == m_rings.constEnd() ? 0.0 : found.value().spread());
            element.insert(QStringLiteral("drift"),
                           found == m_rings.constEnd() ? 0.0 : found.value().drift());

            // How many of them there are, as a number rather than as the
            // word the document holds, so the view does not have to know
            // what a quality is.
            element.insert(QStringLiteral("particles"),
                           particlesIn(ringQualityFromName(
                               element.value(QStringLiteral("quality")).toString())));

            if (element.value(QStringLiteral("cycleColors")).toBool()) {
                const qreal turned = std::fmod(m_sceneTimeMs / 1000.0 / kColourTurnSeconds, 1.0);

                element.insert(
                    QStringLiteral("hueShift"),
                    std::fmod(element.value(QStringLiteral("hueShift")).toReal() + turned, 1.0));
            }
        }

        if (layer.type == QString::fromUtf8(kInkType)) {
            const auto found = m_ink.constFind(layer.id);

            // What the flow is doing, for the simulation to be given. Not
            // one filament of it is worked out here: there are tens of
            // thousands and they live on the graphics card.
            element.insert(QStringLiteral("burst"),
                           found == m_ink.constEnd() ? 0.0 : found.value().burst());
            element.insert(QStringLiteral("pulse"),
                           found == m_ink.constEnd() ? 0.0 : found.value().pulse());
            element.insert(QStringLiteral("brightness"),
                           found == m_ink.constEnd() ? 1.0 : found.value().brightness());

            // And what the music has been doing over seconds, which is what
            // decides what the ink is doing at all rather than how hard it
            // is twitching.
            element.insert(QStringLiteral("intensity"),
                           found == m_ink.constEnd() ? 0.0 : found.value().intensity());
            element.insert(QStringLiteral("character"),
                           found == m_ink.constEnd() ? 0.0 : found.value().character());
            element.insert(QStringLiteral("buildUp"),
                           found == m_ink.constEnd() ? 0.0 : found.value().buildUp());
            element.insert(QStringLiteral("drop"),
                           found == m_ink.constEnd() ? 0.0 : found.value().drop());
            element.insert(QStringLiteral("silent"),
                           found == m_ink.constEnd() ? true : found.value().isSilent());

            element.insert(QStringLiteral("secondary"),
                           found == m_ink.constEnd() ? 0.0 : found.value().secondary());
            element.insert(QStringLiteral("secondaryEpoch"),
                           found == m_ink.constEnd() ? 0.0 : found.value().secondaryEpoch());
            element.insert(QStringLiteral("secondaryCount"),
                           found == m_ink.constEnd() ? 0.0
                                                     : found.value().settings().secondaryCount);

            element.insert(QStringLiteral("coreSqueeze"),
                           found == m_ink.constEnd() ? 0.0 : found.value().coreSqueeze());
            element.insert(QStringLiteral("coreStretch"),
                           found == m_ink.constEnd() ? 0.0 : found.value().coreStretch());

            // The three bands as they were heard, for the beat meter.
            element.insert(QStringLiteral("low"),
                           found == m_ink.constEnd() ? 0.0 : found.value().low());
            element.insert(QStringLiteral("middle"),
                           found == m_ink.constEnd() ? 0.0 : found.value().middle());
            element.insert(QStringLiteral("high"),
                           found == m_ink.constEnd() ? 0.0 : found.value().high());
            element.insert(QStringLiteral("flow"),
                           found == m_ink.constEnd() ? 0.0 : found.value().flow());
            element.insert(QStringLiteral("turbulence"),
                           found == m_ink.constEnd() ? 0.0 : found.value().turbulence());
            element.insert(QStringLiteral("detail"),
                           found == m_ink.constEnd() ? 0.0 : found.value().detail());
            element.insert(QStringLiteral("travelled"),
                           found == m_ink.constEnd() ? 0.0 : found.value().travelled());
            element.insert(QStringLiteral("core"),
                           found == m_ink.constEnd() ? QPointF{} : found.value().core());

            // How far the ink has been gathered back in, which is what a
            // pause looks like: the filaments draw themselves together
            // instead of stopping where they stand.
            element.insert(QStringLiteral("settle"),
                           found == m_ink.constEnd() ? 1.0 : found.value().settle());
            element.insert(QStringLiteral("clusterBreath"),
                           found == m_ink.constEnd() ? 0.0 : found.value().clusterBreath());

            element.insert(QStringLiteral("filaments"),
                           particlesIn(inkQualityFromName(
                               element.value(QStringLiteral("quality")).toString())));

            if (element.value(QStringLiteral("cycleColors")).toBool()) {
                const qreal turned = std::fmod(m_sceneTimeMs / 1000.0 / kColourTurnSeconds, 1.0);

                element.insert(
                    QStringLiteral("hueShift"),
                    std::fmod(element.value(QStringLiteral("hueShift")).toReal() + turned, 1.0));
            }
        }

        if (layer.type == QString::fromUtf8(kLightsType)) {
            const auto found = m_lights.constFind(layer.id);

            // A rig nobody has played anything to yet is still a rig: the
            // house lights, worked out from the settings alone.
            ConcertLights resting;
            if (found == m_lights.constEnd()) {
                resting.configure(lightSettingsFrom(element));
            }

            const ConcertLights& rig = found == m_lights.constEnd() ? resting : found.value();

            // A few dozen numbers for the whole rig. Every pixel of it is
            // lit by the shader from these; nothing here knows how big the
            // screen is.
            element.insert(QStringLiteral("beamList"), QVariant::fromValue(rig.beamList()));
            element.insert(QStringLiteral("gather"), rig.gather());
            element.insert(QStringLiteral("washNow"), rig.wash());
            element.insert(QStringLiteral("washColor"), rig.washColor());
            element.insert(QStringLiteral("spotNow"), rig.spot());
            element.insert(QStringLiteral("spotColor"), rig.spotColor());
            element.insert(QStringLiteral("flash"), rig.flash());
            element.insert(QStringLiteral("hazeTravelled"), rig.hazeTravelled());
            element.insert(QStringLiteral("warmth"), rig.warmth());
            element.insert(QStringLiteral("presence"), rig.presence());
        }

        if (layer.type == QString::fromUtf8(kPixelHeartType)) {
            const auto found = m_hearts.constFind(layer.id);

            // A heart nobody has played anything to yet is still a heart,
            // at rest on its grid.
            PixelHeart resting;
            if (found == m_hearts.constEnd()) {
                resting.configure(heartSettingsFrom(element));
            }

            const PixelHeart& heart = found == m_hearts.constEnd() ? resting : found.value();

            element.insert(QStringLiteral("squares"), QVariant::fromValue(heart.squares()));
            element.insert(QStringLiteral("swell"), heart.swell());
            element.insert(QStringLiteral("flash"), heart.flash());
            element.insert(QStringLiteral("across"), heart.across());
            element.insert(QStringLiteral("down"), heart.down());
        }

        if (layer.type == QString::fromUtf8(kShadertoyType)) {
            const auto found = m_shadertoys.constFind(layer.id);
            const ShadertoyClock clock =
                found == m_shadertoys.constEnd() ? ShadertoyClock{} : found.value();

            element.insert(QStringLiteral("time"), clock.time());
            element.insert(QStringLiteral("timeDelta"), clock.timeDelta());
            element.insert(QStringLiteral("frameCount"), clock.frameCount());
            element.insert(QStringLiteral("audio"), QVariant::fromValue(clock.audio()));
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
            element.insert(QStringLiteral("strings"), stateOfStrings(layer.id));

            if (element.value(QStringLiteral("cycleColors")).toBool()) {
                // Round the wheel on the scene's own clock, slowly: this is
                // a wallpaper, not a light show.
                const qreal turned = std::fmod(m_sceneTimeMs / 1000.0 / kColourTurnSeconds, 1.0);

                element.insert(
                    QStringLiteral("hueShift"),
                    std::fmod(element.value(QStringLiteral("hueShift")).toReal() + turned, 1.0));
            }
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
