#include "view/lyrics_view_model.h"

#include "core/lyrics_document.h"
#include "core/lyrics_line.h"
#include "state/i_lyrics_state_source.h"
#include "state/lyrics_state.h"

namespace lw::view {

LyricsViewModel::LyricsViewModel(state::ILyricsStateSource& source, QObject* parent)
    : QObject(parent), m_source(source) {
    connect(
        &m_source, &state::ILyricsStateSource::trackChanged, this, [this] { emit trackChanged(); });
    connect(
        &m_source, &state::ILyricsStateSource::lyricsChanged, this, [this] { onLyricsChanged(); });
    connect(&m_source, &state::ILyricsStateSource::activeLineChanged, this, [this] {
        emit activeLineChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::playbackStateChanged, this, [this] {
        emit playbackChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::statusChanged, this, [this] {
        emit statusChanged();
    });
    connect(&m_source,
            &state::ILyricsStateSource::themeChanged,
            this,
            [this](const QJsonObject& theme) {
                // A theme changed in the settings window redraws what is on screen,
                // which is why the theme travels with the state at all.
                m_theme.setFromJson(theme);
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

    refreshEverything();
}

void LyricsViewModel::refreshEverything() {
    const state::LyricsState current = m_source.state();

    onLyricsChanged();
    if (!current.theme.isEmpty()) {
        m_theme.setFromJson(current.theme);
    }

    emit trackChanged();
    emit activeLineChanged();
    emit playbackChanged();
    emit statusChanged();
    emit lyricsVisibleChanged();
    emit desktopVisibleChanged();
    emit connectedChanged();
}

void LyricsViewModel::onLyricsChanged() {
    const core::LyricsDocument document = m_source.state().document;

    // Flattened once, when the lyrics arrive, rather than every time the view
    // asks: the view asks on every line change.
    m_synced = document.kind() == core::LyricsKind::Synced;
    m_plainText = document.plainText();

    m_lines.clear();
    m_lines.reserve(document.lines().size());
    for (const core::LyricsLine& line : document.lines()) {
        m_lines.append(line.text);
    }

    emit linesChanged();
}

QString LyricsViewModel::trackTitle() const {
    return m_source.state().track.title;
}

QString LyricsViewModel::trackArtist() const {
    return m_source.state().track.artist;
}

QStringList LyricsViewModel::lines() const {
    return m_lines;
}

QString LyricsViewModel::plainText() const {
    return m_plainText;
}

bool LyricsViewModel::hasSyncedLyrics() const {
    return m_synced && !m_lines.isEmpty();
}

bool LyricsViewModel::hasLyrics() const {
    return !m_lines.isEmpty() || !m_plainText.isEmpty();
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
    emit wallpaperUrlChanged();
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
}

bool LyricsViewModel::isDesktopVisible() const {
    return m_source.state().desktopVisible;
}

Theme* LyricsViewModel::theme() {
    return &m_theme;
}

}  // namespace lw::view
