#include "view/lyrics_view_model.h"

#include "core/lyric_timing.h"
#include "core/lyrics_document.h"
#include "core/lyrics_line.h"
#include "state/i_lyrics_state_source.h"
#include "state/lyrics_state.h"
#include "style/album_accent.h"
#include "view/qml_types.h"

#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QScreen>
#include <QVariantMap>

#include <algorithm>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace lw::view {

namespace {

// How light a picture is on the whole, from nought to one: the middle of what
// the eye would say of it, not of how much light it gives.
[[nodiscard]] qreal lightnessOf(const QImage& picture) {
    const QImage few = picture.scaled(16, 16, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                           .convertToFormat(QImage::Format_RGB32);
    qreal sum = 0.0;
    for (int y = 0; y < few.height(); ++y) {
        for (int x = 0; x < few.width(); ++x) {
            sum += qGray(few.pixel(x, y));
        }
    }
    return sum / (255.0 * few.width() * few.height());
}

[[nodiscard]] QVariantList wordsForQml(const QList<core::SungWord>& words) {
    QVariantList entries;
    entries.reserve(words.size());
    for (const core::SungWord& word : words) {
        QVariantMap entry;
        entry.insert(QStringLiteral("text"), word.text);
        entry.insert(QStringLiteral("startMs"), word.startMs);
        entry.insert(QStringLiteral("endMs"), word.endMs);
        entries.append(entry);
    }
    return entries;
}

}  // namespace

LyricsViewModel::LyricsViewModel(state::ILyricsStateSource& source, QObject* parent)
    : QObject(parent), m_source(source) {
    // The view's QML draws its strings with a type of this module's own.
    // Registering it here means every engine that shows the view has it,
    // because every one of them is handed one of these first.
    registerQmlTypes();

    connect(
        &m_source, &state::ILyricsStateSource::trackChanged, this, [this] { emit trackChanged(); });
    connect(
        &m_source, &state::ILyricsStateSource::lyricsChanged, this, [this] { onLyricsChanged(); });
    connect(&m_source, &state::ILyricsStateSource::activeLineChanged, this, [this] {
        rebuildActiveWords();
        emit activeLineChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::positionChanged, this, [this] {
        onPositionChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::playbackStateChanged, this, [this] {
        // A song taken up again goes on from where it was left, and not from
        // where it would be had it never stopped: the position is told only
        // when it is another, and over a pause it is the same.
        onPositionChanged();
        emit playbackChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::statusChanged, this, [this] {
        emit statusChanged();
    });
    connect(&m_source,
            &state::ILyricsStateSource::styleChanged,
            this,
            [this](const QJsonObject& style) {
                // An edit in the style editor redraws what is already on
                // screen, which is why the document travels with the state at
                // all rather than being read from a file here.
                m_style.setFromJson(style);
            });
    connect(&m_source, &state::ILyricsStateSource::accentColorChanged, this, [this] {
        emit accentColorChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::artworkChanged, this, [this] {
        ++m_artworkTurn;
        emit artworkChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::lyricsVisibilityChanged, this, [this] {
        emit lyricsVisibleChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::desktopVisibilityChanged, this, [this] {
        emit desktopVisibleChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::connectedChanged, this, [this] {
        emit connectedChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::stateReplaced, this, [this] {
        refreshEverything();
    });

    // How often the system's own setting is looked at again: a call that
    // costs nothing, once every few seconds.
    constexpr int motionCheckMs = 4000;
    m_motionCheck = new QTimer(this);
    m_motionCheck->setInterval(motionCheckMs);
    connect(m_motionCheck, &QTimer::timeout, this, [this] { readReduceMotion(); });
    m_motionCheck->start();
    readReduceMotion();

    refreshEverything();
}

void LyricsViewModel::pinReduceMotion(bool reduce) {
    m_motionCheck->stop();
    if (reduce != m_reduceMotion) {
        m_reduceMotion = reduce;
        emit reduceMotionChanged();
    }
}

void LyricsViewModel::readReduceMotion() {
    bool reduce = false;
#ifdef Q_OS_WIN
    BOOL animate = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0) != 0) {
        reduce = animate == FALSE;
    }
#endif
    if (reduce == m_reduceMotion) {
        return;
    }
    m_reduceMotion = reduce;
    emit reduceMotionChanged();
}

bool LyricsViewModel::reduceMotion() const {
    return m_reduceMotion;
}

void LyricsViewModel::refreshEverything() {
    const state::LyricsState current = m_source.state();

    onLyricsChanged();
    onPositionChanged();
    m_style.setFromJson(current.style);

    emit trackChanged();
    emit activeLineChanged();
    emit playbackChanged();
    emit statusChanged();
    emit lyricsVisibleChanged();
    emit desktopVisibleChanged();
    emit connectedChanged();
    emit accentColorChanged();
    ++m_artworkTurn;
    emit artworkChanged();
}

void LyricsViewModel::onLyricsChanged() {
    const core::LyricsDocument document = m_source.state().document;

    // Flattened once, when the lyrics arrive, rather than every time the view
    // asks: the view asks on every line change.
    m_synced = document.kind() == core::LyricsKind::Synced;
    m_plainText = document.plainText();

    m_lines.clear();
    m_lineTimes.clear();
    m_lineWords.clear();
    m_wordsOverMs = 0;

    if (m_synced) {
        m_lines.reserve(document.lines().size());
        m_lineTimes.reserve(document.lines().size());
        m_lineWords.reserve(document.lines().size());
        for (qsizetype i = 0; i < document.lines().size(); ++i) {
            const core::LyricsLine& line = document.lines().at(i);
            m_lines.append(line.text);
            m_lineTimes.append(static_cast<double>(line.timeMs));

            // One appended to another, a list would be put into it entry by
            // entry: wrapped, it goes in as the one thing it is.
            const qint64 nextMs =
                i + 1 < document.lines().size() ? document.lines().at(i + 1).timeMs : 0;
            m_lineWords.append(QVariant::fromValue(
                line.words.isEmpty() ? QVariantList{} : wordsForQml(core::sungWords(line, nextMs))));
        }
        if (!document.lines().isEmpty()) {
            const core::LyricsLine& last = document.lines().last();
            const QList<core::SungWord> words = core::sungWords(last, 0);
            m_wordsOverMs = words.isEmpty() ? last.timeMs : words.last().endMs;
        }
    } else if (!m_plainText.isEmpty()) {
        // Split here rather than in the view, so that the view has one kind
        // of thing to draw and one box to fit it in. Keeping the blank lines
        // keeps the verses apart.
        m_lines = m_plainText.split(QLatin1Char('\n'));
    }

    rebuildActiveWords();

    emit linesChanged();
}

void LyricsViewModel::onPositionChanged() {
    m_positionMs = m_source.state().positionMs;

    // Stamped on arrival rather than at the other end: the two sides do not
    // share a clock, and the trip between them is shorter than a frame.
    m_positionHeardAtMs = nowMs();
    emit positionTold();
}

void LyricsViewModel::rebuildActiveWords() {
    m_activeWords.clear();
    m_activeWordsForQml.clear();
    m_activeLineStartMs = 0;
    m_activeLineEndMs = 0;

    const state::LyricsState current = m_source.state();
    const QList<core::LyricsLine>& lines = current.document.lines();

    const int index = current.activeLineIndex;
    if (index < 0 || index >= lines.size()) {
        return;
    }

    const qint64 nextLineMs =
        index + 1 < lines.size() ? lines.at(index + 1).timeMs : current.track.durationMs;

    m_activeWords = core::sungWords(lines.at(index), nextLineMs);
    m_activeLineStartMs = lines.at(index).timeMs;
    m_activeLineEndMs = m_activeWords.isEmpty() ? m_activeLineStartMs : m_activeWords.last().endMs;

    m_activeWordsForQml = wordsForQml(m_activeWords);
}

qint64 LyricsViewModel::nowMs() const {
    return m_clock != nullptr ? m_clock->nowMs() : m_ownClock.nowMs();
}

void LyricsViewModel::setClock(core::IClock* clock) {
    m_clock = clock;
    m_positionHeardAtMs = nowMs();
}

QVariantList LyricsViewModel::activeWords() const {
    return m_activeWordsForQml;
}

qint64 LyricsViewModel::activeLineStartMs() const {
    return m_activeLineStartMs;
}

qint64 LyricsViewModel::activeLineEndMs() const {
    return m_activeLineEndMs;
}

qint64 LyricsViewModel::positionNowMs() const {
    if (!isPlaying()) {
        // Paused or stopped: the song is exactly where it was left.
        return m_positionMs;
    }

    return m_positionMs + std::max<qint64>(0, nowMs() - m_positionHeardAtMs);
}

qint64 LyricsViewModel::wordsNowMs() const {
    return positionNowMs() + m_source.state().aheadMs;
}

qreal LyricsViewModel::playedFractionNow() const {
    const qint64 told = trackDurationMs();
    const qint64 lengthMs = told > 0 ? told : m_wordsOverMs;
    if (lengthMs <= 0) {
        return 0.0;
    }

    return std::clamp(static_cast<qreal>(positionNowMs()) / static_cast<qreal>(lengthMs), 0.0, 1.0);
}

qreal LyricsViewModel::sungFractionNow() const {
    return core::sungFraction(m_activeWords, positionNowMs());
}

int LyricsViewModel::sungWordNow() const {
    return core::wordAt(m_activeWords, positionNowMs());
}

QString LyricsViewModel::trackTitle() const {
    return m_source.state().track.title;
}

QString LyricsViewModel::trackArtist() const {
    return m_source.state().track.artist;
}

qint64 LyricsViewModel::trackDurationMs() const {
    return std::max<qint64>(0, m_source.state().track.durationMs);
}

QStringList LyricsViewModel::lines() const {
    return m_lines;
}

QVariantList LyricsViewModel::lineTimes() const {
    return m_lineTimes;
}

QVariantList LyricsViewModel::lineWords() const {
    return m_lineWords;
}

QString LyricsViewModel::plainText() const {
    return m_plainText;
}

bool LyricsViewModel::hasSyncedLyrics() const {
    return m_synced && !m_lines.isEmpty();
}

bool LyricsViewModel::hasLyrics() const {
    return !m_lines.isEmpty();
}

int LyricsViewModel::activeLineIndex() const {
    return m_source.state().activeLineIndex;
}

bool LyricsViewModel::isPlaying() const {
    return m_source.state().playbackState == core::PlaybackState::Playing;
}

bool LyricsViewModel::isPaused() const {
    return m_source.state().playbackState == core::PlaybackState::Paused;
}

QString LyricsViewModel::statusMessage() const {
    return m_source.state().statusMessage;
}

QStringList LyricsViewModel::statusTags() const {
    return m_source.state().statusTags;
}

bool LyricsViewModel::lyricsVisible() const {
    return m_source.state().lyricsVisible;
}

bool LyricsViewModel::isConnected() const {
    return m_source.isConnected();
}

QUrl LyricsViewModel::wallpaperUrl() const {
    return m_wallpaperUrl;
}

void LyricsViewModel::setWallpaperUrl(const QUrl& url) {
    if (m_wallpaperUrl == url) {
        return;
    }

    m_wallpaperUrl = url;

    // A colour from the picture, worked out here because this is the one
    // moment it changes. The wallpaper is a photograph of somebody's
    // holiday and is read once; the alternative is reading it again on
    // every frame that asks what colour it is.
    m_wallpaperColor = Qt::transparent;
    m_wallpaperLightness = -1.0;

    if (!m_wallpaperUrl.isEmpty()) {
        // Read small: a colour needs a few hundred pixels, not the many
        // millions of a photograph, and decoding all of them stalls
        // whatever thread asked.
        QImageReader reader(m_wallpaperUrl.isLocalFile() ? m_wallpaperUrl.toLocalFile()
                                                         : m_wallpaperUrl.toString());
        const QSize full = reader.size();
        if (full.isValid() && full.width() > 256) {
            reader.setScaledSize(full.scaled(256, 256, Qt::KeepAspectRatio));
        }
        const QImage picture = reader.read();
        if (!picture.isNull()) {
            const QColor taken = style::accentFromArtwork(picture);
            if (taken.isValid()) {
                m_wallpaperColor = taken;
            }
            m_wallpaperLightness = lightnessOf(picture);
        }
    }

    emit wallpaperUrlChanged();
    emit backdropLightnessChanged();
}

QColor LyricsViewModel::wallpaperColor() const {
    return m_wallpaperColor;
}

qreal LyricsViewModel::backdropLightness() const {
    if (m_wallpaperLightness >= 0.0) {
        return m_wallpaperLightness;
    }
    return m_desktopColor.alpha() > 0 ? qGray(m_desktopColor.rgb()) / 255.0 : 0.0;
}

QColor LyricsViewModel::desktopColor() const {
    return m_desktopColor;
}

void LyricsViewModel::setDesktopColor(const QColor& color) {
    if (m_desktopColor == color) {
        return;
    }

    m_desktopColor = color;
    emit desktopColorChanged();
    emit backdropLightnessChanged();
}

bool LyricsViewModel::isDesktopVisible() const {
    return m_source.state().desktopVisible;
}

QRectF LyricsViewModel::availableArea() const {
    if (m_availableArea.isValid()) {
        return m_availableArea;
    }

    // Nobody said, so what this machine's main screen says, in the screen's
    // own pixels rather than the desktop's: a view is drawn on one screen and
    // knows nothing about where that screen sits among the others.
    const QScreen* screen = QGuiApplication::primaryScreen();
    if (screen == nullptr) {
        return {};
    }

    return QRectF(screen->availableGeometry().translated(-screen->geometry().topLeft()));
}

void LyricsViewModel::setAvailableArea(const QRectF& area) {
    if (m_availableArea == area) {
        return;
    }

    m_availableArea = area;
    emit availableAreaChanged();
}

QVariantList LyricsViewModel::artworkPalette() const {
    if (m_paletteTurn == m_artworkTurn + 1) {
        return m_palette;
    }
    m_paletteTurn = m_artworkTurn + 1;
    m_palette.clear();

    const QString where = m_source.state().artworkPath;
    if (where.isEmpty()) {
        return m_palette;
    }

    // Read small, as the wallpaper's colour is: a palette needs a few
    // thousand pixels.
    QImageReader reader(where);
    const QSize full = reader.size();
    if (full.isValid() && full.width() > 128) {
        reader.setScaledSize(full.scaled(128, 128, Qt::KeepAspectRatio));
    }
    for (const QColor& colour : style::paletteFromArtwork(reader.read())) {
        m_palette.append(QVariant::fromValue(colour));
    }
    return m_palette;
}

QUrl LyricsViewModel::artworkUrl() const {
    const QString where = m_source.state().artworkPath;
    if (where.isEmpty()) {
        return {};
    }

    // The picture is written to one of two files by turns, so the same
    // address comes back for another picture, and an image cached under it
    // would show the old one. A number that changes with every picture
    // keeps each address its own; the file is read without it.
    QUrl url = QUrl::fromLocalFile(where);
    url.setQuery(QStringLiteral("v=%1").arg(m_artworkTurn));
    return url;
}

QColor LyricsViewModel::accentColor() const {
    const QString named = m_source.state().accentColor;
    if (named.isEmpty()) {
        return Qt::transparent;
    }

    // Transparent for anything unreadable too: an invalid colour reports
    // full alpha, so whoever asked whether there is one would be told yes
    // and shown black.
    const QColor accent = QColor::fromString(named);
    return accent.isValid() ? accent : QColor(Qt::transparent);
}

style::StyleModel* LyricsViewModel::style() {
    return &m_style;
}

core::IRhythmSource* LyricsViewModel::rhythm() {
    return m_rhythm == nullptr ? &m_silentRhythm : m_rhythm;
}

void LyricsViewModel::setRhythmSource(core::IRhythmSource* source) {
    if (m_rhythm == source) {
        return;
    }

    m_rhythm = source;

    // The scene follows the same beat the view does, because they are the
    // same scene: the words are one of its elements.
    m_style.setRhythmSource(rhythm());

    emit rhythmChanged();
}

}  // namespace lw::view
