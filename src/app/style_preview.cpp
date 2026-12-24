#include "app/style_preview.h"

#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/lyrics_line.h"
#include "core/track_info.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QList>
#include <QScreen>
#include <QStringList>

namespace lw::app {
namespace {

// A line with each of its words sung in turn, longer words for longer, and
// done with well before the next line: a picture of a card is taken towards
// the end of a line, and has to have the words in it.
[[nodiscard]] core::LyricsLine timedLine(qint64 startMs, const QString& text) {
    constexpr int kSungForMs = StylePreview::kLineIntervalMs * 9 / 20;

    core::LyricsLine line{startMs, text, {}};
    const QStringList parts = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);

    // What each counts for: its letters, and a little for being a word.
    constexpr int kWordWeight = 3;
    qsizetype all = 0;
    for (const QString& part : parts) {
        all += part.size() + kWordWeight;
    }
    qsizetype before = 0;
    for (const QString& part : parts) {
        const qsizetype after = before + part.size() + kWordWeight;
        line.words.append({startMs + kSungForMs * before / all, startMs + kSungForMs * after / all, part});
        before = after;
    }
    return line;
}

// A song that does not exist. The words are invented on purpose: the editor
// must never put somebody's lyrics on screen as decoration, and a fixed set
// of lines means the preview looks the same every time it is opened.
//
// They are deliberately uneven. A line long enough to wrap and a line of two
// words are both worth seeing while choosing a width.
const core::LyricsDocument& placeholderSong() {
    static const QStringList words = {
        QStringLiteral("First line of the placeholder song"),
        QStringLiteral("Second line, a little longer than the one before it"),
        QStringLiteral("Third line"),
        QStringLiteral("Fourth line, long enough that it may well wrap onto a second row "
                       "once the words are made larger"),
        QStringLiteral("Fifth line"),
        QStringLiteral("Sixth line, after a pause"),
        QStringLiteral("Seventh line"),
        QStringLiteral("Eighth line, shorter again"),
        QStringLiteral("Ninth line"),
        QStringLiteral("Tenth and last line"),
    };

    static const core::LyricsDocument song = [] {
        QList<core::LyricsLine> lines;
        lines.reserve(words.size());
        for (qsizetype index = 0; index < words.size(); ++index) {
            lines.append(timedLine(index * StylePreview::kLineIntervalMs, words.at(index)));
        }
        return core::LyricsDocument::synced(lines);
    }();

    return song;
}

[[nodiscard]] core::TrackInfo placeholderTrack() {
    core::TrackInfo track;
    track.title = QStringLiteral("Placeholder Song");
    track.artist = QStringLiteral("Placeholder Artist");
    track.durationMs = placeholderSong().lines().size() * StylePreview::kLineIntervalMs;
    return track;
}

}  // namespace

StylePreview::StylePreview(QObject* parent)
    : QObject(parent), m_publisher(std::make_unique<state::LyricsStatePublisher>()) {
    // The preview draws the same view the desktop does, so it needs the
    // same types registered.
    view::registerQmlTypes();

    m_source = std::make_unique<state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<view::LyricsViewModel>(*m_source);

    // The preview follows the invented beat rather than the silence of a
    // desktop with nothing playing.
    m_model->setRhythmSource(&m_rhythm);

    // The gallery's pictures, kept between runs. Ones not looked at for a
    // month are of looks nobody has any more, and go.
    const QString folder =
        QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/previews");
    if (QDir().mkpath(folder)) {
        m_previewFolder = QUrl::fromLocalFile(folder);

        const QDateTime stale = QDateTime::currentDateTime().addDays(-30);
        const QFileInfoList kept = QDir(folder).entryInfoList({QStringLiteral("*.png")}, QDir::Files);
        for (const QFileInfo& file : kept) {
            if (file.lastModified() < stale) {
                QFile::remove(file.absoluteFilePath());
            }
        }
    }

    m_publisher->beginTrack(placeholderTrack());
    m_publisher->setLyrics(placeholderSong());
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    m_publisher->setLyricsVisible(true);
    m_publisher->setDesktopVisible(false);

    m_timer.setInterval(kLineIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &StylePreview::step);

    if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        m_screenSize = screen->geometry().size();
    }

    step();
}

StylePreview::~StylePreview() = default;

view::LyricsViewModel* StylePreview::lyrics() {
    return m_model.get();
}

bool StylePreview::isKept(const QUrl& file) const {
    return file.isLocalFile() && QFileInfo::exists(file.toLocalFile());
}

QUrl StylePreview::previewFolder() const {
    return m_previewFolder;
}

core::IRhythmSource* StylePreview::rhythm() {
    return &m_rhythm;
}

QSize StylePreview::screenSize() const {
    return m_screenSize;
}

void StylePreview::setScreenSize(const QSize& size) {
    if (m_screenSize == size || !size.isValid() || size.isEmpty()) {
        return;
    }

    m_screenSize = size;
    emit screenSizeChanged();
}

bool StylePreview::isRunning() const {
    return m_timer.isActive();
}

void StylePreview::setRunning(bool running) {
    if (isRunning() == running) {
        return;
    }

    // Nothing moves while the editor is closed. A loop running behind a
    // window nobody is looking at is exactly the kind of work this
    // application does not do.
    m_rhythm.setRunning(running);

    // And the scene itself rests with it: told nobody can see it, the view
    // stops its clock and draws nothing more, the way the wallpaper does
    // behind a full-screen window.
    m_publisher->setDesktopVisible(running);

    if (running) {
        m_timer.start();
    } else {
        m_timer.stop();
    }

    emit runningChanged();
}

bool StylePreview::showsIcons() const {
    return m_showIcons;
}

void StylePreview::setShowIcons(bool show) {
    if (m_showIcons == show) {
        return;
    }

    m_showIcons = show;
    emit showIconsChanged();
}

bool StylePreview::showsWallpaper() const {
    return m_showWallpaper;
}

void StylePreview::setShowWallpaper(bool show) {
    if (m_showWallpaper == show) {
        return;
    }

    m_showWallpaper = show;
    m_model->setWallpaperUrl(m_showWallpaper ? m_wallpaperUrl : QUrl{});
    emit showWallpaperChanged();
}

void StylePreview::setWordByWord(bool enabled) {
    m_publisher->setLyrics(enabled ? placeholderSong() : placeholderSong().withoutWordTimes());
}

void StylePreview::setLineIntervalMs(int intervalMs) {
    m_timer.setInterval(qMax(1, intervalMs));
}

int StylePreview::activeLine() const {
    return m_line;
}

void StylePreview::setStyle(const QJsonObject& style) {
    m_publisher->setStyle(style);
}

void StylePreview::setAccentColor(const QString& color) {
    m_publisher->setAccentColor(color);
}

void StylePreview::setWallpaper(const QUrl& url, const QColor& desktopColor) {
    // Kept, and only handed on while it is being shown: an address the
    // view is given is a picture it decodes.
    m_wallpaperUrl = url;
    m_model->setWallpaperUrl(m_showWallpaper ? m_wallpaperUrl : QUrl{});
    m_model->setDesktopColor(desktopColor);
}

void StylePreview::step() {
    const qsizetype lines = placeholderSong().lines().size();
    if (lines <= 0) {
        return;
    }

    m_line = static_cast<int>((m_line + 1) % lines);

    // The position as well as the line: a style that draws the words as they
    // are sung reads the position, and in the preview nothing else would
    // ever move it.
    m_publisher->setPositionMs(placeholderSong().lines().at(m_line).timeMs);
    m_publisher->setActiveLineIndex(m_line);
}

}  // namespace lw::app
