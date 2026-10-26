#pragma once

#include "state/i_lyrics_state_source.h"
#include "state/lyrics_state.h"

#include <QObject>

namespace lw::state {

class LyricsStatePublisher;

// The stream when the view runs in the same process, which is the case on
// Windows.
//
// There is nothing to serialise and nothing to connect to, so this is a
// direct hand-over: it watches the publisher and turns each change into the
// signal the view is waiting for. Its only job is to make the in-process case
// look exactly like the socket case from the view's side.
class InProcessStateSource final : public ILyricsStateSource {
    Q_OBJECT

public:
    // The publisher must outlive this object.
    explicit InProcessStateSource(const LyricsStatePublisher& publisher, QObject* parent = nullptr);

    [[nodiscard]] LyricsState state() const override;

    // Always true: the application cannot be unreachable from inside itself.
    [[nodiscard]] bool isConnected() const override;

private:
    void onFieldChanged(StateField field, const LyricsState& state);

    const LyricsStatePublisher& m_publisher;
};

}  // namespace lw::state
