#include "state/lyrics_state_publisher.h"

namespace lw::state {

LyricsStatePublisher::LyricsStatePublisher(QObject* parent) : QObject(parent) {}

const LyricsState& LyricsStatePublisher::state() const {
    return m_state;
}

void LyricsStatePublisher::setTrack(const core::TrackInfo& track) {
    if (m_state.track == track) {
        return;
    }

    m_state.track = track;
    announce(StateField::Track);
}

void LyricsStatePublisher::setLyrics(const core::LyricsDocument& document) {
    if (m_state.document == document) {
        return;
    }

    m_state.document = document;
    announce(StateField::Lyrics);
}

void LyricsStatePublisher::setActiveLineIndex(int index) {
    if (m_state.activeLineIndex == index) {
        return;
    }

    m_state.activeLineIndex = index;
    announce(StateField::ActiveLine);
}

void LyricsStatePublisher::setPositionMs(qint64 positionMs) {
    // The same number again says something new while the song plays: that it is
    // there now, and not since it was last said.
    if (m_state.positionMs == positionMs && m_state.playbackState != core::PlaybackState::Playing) {
        return;
    }

    m_state.positionMs = positionMs;
    announce(StateField::Position);
}

void LyricsStatePublisher::setAheadMs(qint64 aheadMs) {
    if (m_state.aheadMs == aheadMs) {
        return;
    }

    m_state.aheadMs = aheadMs;
    announce(StateField::Ahead);
}

void LyricsStatePublisher::setPlaybackState(core::PlaybackState playbackState) {
    if (m_state.playbackState == playbackState) {
        return;
    }

    m_state.playbackState = playbackState;
    announce(StateField::Playback);
}

void LyricsStatePublisher::setStatus(const QString& message, const QStringList& tags) {
    if (m_state.statusMessage == message && m_state.statusTags == tags) {
        return;
    }

    m_state.statusMessage = message;
    m_state.statusTags = tags;
    announce(StateField::Status);
}

void LyricsStatePublisher::setStyle(const QJsonObject& style) {
    if (m_state.style == style) {
        return;
    }

    m_state.style = style;
    announce(StateField::Style);
}

void LyricsStatePublisher::setAccentColor(const QString& color) {
    if (m_state.accentColor == color) {
        return;
    }

    m_state.accentColor = color;
    announce(StateField::Accent);
}

void LyricsStatePublisher::setArtworkPath(const QString& path) {
    if (m_state.artworkPath == path) {
        return;
    }

    m_state.artworkPath = path;
    announce(StateField::Artwork);
}

void LyricsStatePublisher::setLyricsVisible(bool visible) {
    if (m_state.lyricsVisible == visible) {
        return;
    }

    m_state.lyricsVisible = visible;
    announce(StateField::Visibility);
}

void LyricsStatePublisher::setDesktopVisible(bool visible) {
    if (m_state.desktopVisible == visible) {
        return;
    }

    m_state.desktopVisible = visible;
    announce(StateField::DesktopVisibility);
}

void LyricsStatePublisher::beginTrack(const core::TrackInfo& track) {
    // The order matters: the lines and the current line are cleared before the
    // new track is announced, so no view ever draws one song's title above
    // another song's words.
    setActiveLineIndex(-1);
    setPositionMs(0);
    setLyrics(core::LyricsDocument{});
    setStatus(QString{}, QStringList{});
    setTrack(track);
}

void LyricsStatePublisher::announce(StateField field) {
    emit fieldChanged(field, m_state);
}

}  // namespace lw::state
