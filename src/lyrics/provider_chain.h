#pragma once

#include "core/i_lyrics_provider.h"
#include "core/status_event.h"
#include "core/track_info.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QtGlobal>

#include <map>

namespace lw::lyrics {

// Asks several lyrics sources in turn and answers with the first one that
// finds something.
//
// A source that finds nothing is not an error; the next one is asked. A
// source that could not look at all, because the network is down, is
// remembered: if nothing else finds anything either, the chain reports a
// failure rather than "no lyrics exist", so a temporary outage is never
// mistaken for a definitive answer and cached as one.
//
// Adding a source is adding it here. Nothing else in the application changes.
class ProviderChain final : public core::ILyricsProvider {
    Q_OBJECT

public:
    explicit ProviderChain(QObject* parent = nullptr);

    // The chain observes its providers and does not own them; order is the
    // order they are asked in.
    void addProvider(core::ILyricsProvider* provider);
    [[nodiscard]] int providerCount() const;

    [[nodiscard]] QString id() const override;

    void request(quint64 requestId, const core::TrackInfo& track) override;
    void cancel(quint64 requestId) override;

private:
    struct Attempt {
        core::TrackInfo track;
        int providerIndex = 0;
        bool sawFailure = false;
        core::StatusEvent lastFailure;
    };

    void askNext(quint64 requestId);
    void onProviderResult(int providerIndex, quint64 requestId, const core::LyricsResult& result);
    void onProviderFailure(int providerIndex, quint64 requestId, const core::StatusEvent& status);
    void finishWithNothing(quint64 requestId);

    QList<core::ILyricsProvider*> m_providers;
    std::map<quint64, Attempt> m_attempts;
};

}  // namespace lw::lyrics
