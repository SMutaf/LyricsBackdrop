#include "style/style_model.h"

#include "style/path_points.h"
#include "style/property_schema.h"
#include "style/style_migration.h"

#include <QList>
#include <QPointF>

namespace lw::style {
namespace {

// Often enough to look continuous, and the one clock the scene has. It runs
// only while something is actually being carried by the music.
constexpr int kTickMs = 16;

// A step this long or longer is a machine that was busy elsewhere; the
// scene catches up rather than leaping.
constexpr int kLongestStepMs = 100;

}  // namespace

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

bool StyleModel::isReacting() const {
    return m_document.hasAnyReaction();
}

bool StyleModel::isMoving() const {
    return m_moving;
}

QVariant StyleModel::value(const QString& layerId, const QString& key) const {
    return m_document.value(layerId, key);
}

void StyleModel::advance(int elapsedMs) {
    const int step = qBound(0, elapsedMs, kLongestStepMs);
    if (step == 0) {
        return;
    }

    const bool listening = m_rhythm != nullptr && m_rhythm->isActive();
    const core::RhythmFrame frame = m_rhythm == nullptr ? core::RhythmFrame{} : m_rhythm->frame();

    m_engine.advance(frame, listening, step);

    // The scene's own clock, which is what carries a wave along a path. It
    // stands still when the scene does.
    m_sceneTimeMs += step;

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
    const bool wanted = isReacting() && (listening || !m_engine.atRest());

    if (wanted == m_tick.isActive()) {
        return;
    }

    if (wanted) {
        m_since.start();
        m_tick.start();
    } else {
        m_tick.stop();
    }

    if (m_moving != wanted) {
        m_moving = wanted;
        emit movingChanged();
    }
}

void StyleModel::tick() {
    const int elapsed = m_since.isValid() ? static_cast<int>(m_since.restart()) : kTickMs;
    advance(elapsed);

    // Whether there is any reason to carry on.
    considerTicking();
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

        drawn.append(element);
    }

    m_elements = drawn;
}

}  // namespace lw::style
