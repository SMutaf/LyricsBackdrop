#include "state/in_process_state_source.h"

#include "state/lyrics_state_publisher.h"

namespace lw::state {

InProcessStateSource::InProcessStateSource(const LyricsStatePublisher& publisher, QObject* parent)
    : ILyricsStateSource(parent), m_publisher(publisher) {
    connect(&m_publisher,
            &LyricsStatePublisher::fieldChanged,
            this,
            &InProcessStateSource::onFieldChanged);
}

LyricsState InProcessStateSource::state() const {
    return m_publisher.state();
}

bool InProcessStateSource::isConnected() const {
    return true;
}

void InProcessStateSource::onFieldChanged(StateField field, const LyricsState& state) {
    switch (field) {
    case StateField::Track:
        emit trackChanged(state.track);
        break;
    case StateField::Lyrics:
        emit lyricsChanged(state.document);
        break;
    case StateField::ActiveLine:
        emit activeLineChanged(state.activeLineIndex);
        break;
    case StateField::Position:
        emit positionChanged(state.positionMs);
        break;
    case StateField::Ahead:
        emit aheadChanged(state.aheadMs);
        break;
    case StateField::Playback:
        emit playbackStateChanged(state.playbackState);
        break;
    case StateField::Status:
        emit statusChanged(state.statusMessage, state.statusTags);
        break;
    case StateField::Style:
        emit styleChanged(state.style);
        break;
    case StateField::Accent:
        emit accentColorChanged(state.accentColor);
        break;
    case StateField::Artwork:
        emit artworkChanged(state.artworkPath);
        break;
    case StateField::Visibility:
        emit lyricsVisibilityChanged(state.lyricsVisible);
        break;
    case StateField::DesktopVisibility:
        emit desktopVisibilityChanged(state.desktopVisible);
        break;
    }
}

}  // namespace lw::state
