#include "lyrics/provider_chain.h"

#include "core/lyrics_result.h"

namespace lw::lyrics {

ProviderChain::ProviderChain(QObject* parent) : core::ILyricsProvider(parent) {}

void ProviderChain::addProvider(core::ILyricsProvider* provider) {
    if (provider == nullptr || provider == this || m_providers.contains(provider)) {
        return;
    }

    const int index = static_cast<int>(m_providers.size());
    m_providers.append(provider);

    connect(provider,
            &core::ILyricsProvider::resultReady,
            this,
            [this, index](quint64 requestId, const core::LyricsResult& result) {
                onProviderResult(index, requestId, result);
            });

    connect(provider,
            &core::ILyricsProvider::requestFailed,
            this,
            [this, index](quint64 requestId, const core::StatusEvent& status) {
                onProviderFailure(index, requestId, status);
            });
}

int ProviderChain::providerCount() const {
    return static_cast<int>(m_providers.size());
}

QString ProviderChain::id() const {
    return QStringLiteral("chain");
}

void ProviderChain::request(quint64 requestId, const core::TrackInfo& track) {
    cancel(requestId);

    if (m_providers.isEmpty()) {
        emit resultReady(requestId, core::LyricsResult::notFound(id()));
        return;
    }

    Attempt attempt;
    attempt.track = track;
    attempt.providerIndex = 0;
    m_attempts.emplace(requestId, attempt);

    askNext(requestId);
}

void ProviderChain::cancel(quint64 requestId) {
    const auto attempt = m_attempts.find(requestId);
    if (attempt == m_attempts.end()) {
        return;
    }

    const int index = attempt->second.providerIndex;
    m_attempts.erase(attempt);

    if (index >= 0 && index < m_providers.size()) {
        m_providers.at(index)->cancel(requestId);
    }
}

void ProviderChain::askNext(quint64 requestId) {
    const auto attempt = m_attempts.find(requestId);
    if (attempt == m_attempts.end()) {
        return;
    }

    if (attempt->second.providerIndex >= m_providers.size()) {
        finishWithNothing(requestId);
        return;
    }

    // The track is passed on untouched: each source decides for itself how to
    // turn it into a query.
    m_providers.at(attempt->second.providerIndex)->request(requestId, attempt->second.track);
}

void ProviderChain::onProviderResult(int providerIndex,
                                     quint64 requestId,
                                     const core::LyricsResult& result) {
    const auto attempt = m_attempts.find(requestId);
    if (attempt == m_attempts.end() || attempt->second.providerIndex != providerIndex) {
        // Either the request was cancelled, or this is a late answer from a
        // source the chain has already moved past.
        return;
    }

    if (result.found()) {
        m_attempts.erase(attempt);
        emit resultReady(requestId, result);
        return;
    }

    ++attempt->second.providerIndex;
    askNext(requestId);
}

void ProviderChain::onProviderFailure(int providerIndex,
                                      quint64 requestId,
                                      const core::StatusEvent& status) {
    const auto attempt = m_attempts.find(requestId);
    if (attempt == m_attempts.end() || attempt->second.providerIndex != providerIndex) {
        return;
    }

    // Remembered so the chain can tell "nothing exists" apart from "nobody
    // could look".
    attempt->second.sawFailure = true;
    attempt->second.lastFailure = status;

    ++attempt->second.providerIndex;
    askNext(requestId);
}

void ProviderChain::finishWithNothing(quint64 requestId) {
    const auto attempt = m_attempts.find(requestId);
    if (attempt == m_attempts.end()) {
        return;
    }

    const bool sawFailure = attempt->second.sawFailure;
    const core::StatusEvent failure = attempt->second.lastFailure;
    m_attempts.erase(attempt);

    if (sawFailure) {
        emit requestFailed(requestId, failure);
        return;
    }

    emit resultReady(requestId, core::LyricsResult::notFound(id()));
}

}  // namespace lw::lyrics
