#include "view/lyrics_view_model.h"

#include "core/lyrics_document.h"
#include "core/lyrics_line.h"
#include "state/i_lyrics_state_source.h"
#include "state/lyrics_state.h"
#include "view/qml_types.h"

namespace lw::view {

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
        emit activeLineChanged();
    });
    connect(&m_source, &state::ILyricsStateSource::playbackStateChanged, this, [this] {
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
    m_style.setFromJson(current.style);

    emit trackChanged();
    emit activeLineChanged();
    emit playbackChanged();
    emit statusChanged();
    emit lyricsVisibleChanged();
    emit desktopVisibleChanged();
    emit connectedChanged();
    emit accentColorChanged();
}

void LyricsViewModel::onLyricsChanged() {
    const core::LyricsDocument document = m_source.state().document;

    // Flattened once, when the lyrics arrive, rather than every time the view
    // asks: the view asks on every line change.
    m_synced = document.kind() == core::LyricsKind::Synced;
    m_plainText = document.plainText();

    m_lines.clear();

    if (m_synced) {
        m_lines.reserve(document.lines().size());
        for (const core::LyricsLine& line : document.lines()) {
            m_lines.append(line.text);
        }
    } else if (!m_plainText.isEmpty()) {
        // Split here rather than in the view, so that the view has one kind
        // of thing to draw and one box to fit it in. Keeping the blank lines
        // keeps the verses apart.
        m_lines = m_plainText.split(QLatin1Char('\n'));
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
