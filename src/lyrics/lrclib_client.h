#pragma once

#include "core/i_lyrics_provider.h"
#include "lyrics/lrclib_response.h"

#include <QList>
#include <QObject>
#include <QPair>
#include <QString>
#include <QtGlobal>

#include <map>
#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

namespace lw::lyrics {

// Looks lyrics up on LRCLIB.
//
// A lookup first asks for an exact match on artist, title, album and
// duration. When that finds nothing it searches by artist and title and picks
// the version whose duration fits best, which is the usual case for tracks
// whose metadata the player reports slightly differently.
//
// Every request carries the caller's id, so a late answer for a track that is
// no longer playing can be thrown away, and every request gives up after
// kTimeoutMs rather than leaving the pipeline waiting.
//
// The service is answered-or-not rather than reliable: it returns 503 often
// enough that treating the first one as final loses lyrics that are there.
// A lookup therefore tries once more before giving up.
class LrclibClient final : public core::ILyricsProvider {
    Q_OBJECT

public:
    static constexpr int kTimeoutMs = 5000;

    // How long to wait before trying a request again. Immediately tends
    // to land on the same overloaded moment that failed.
    static constexpr int kRetryDelayMs = 400;

    // The default points at the public instance.
    explicit LrclibClient(QObject* parent = nullptr);
    LrclibClient(QString baseUrl, QObject* parent);
    ~LrclibClient() override;

    [[nodiscard]] QString id() const override;

    void request(quint64 requestId, const core::TrackInfo& track) override;
    void cancel(quint64 requestId) override;

    // Free text search, for the user looking through the versions
    // themselves. Separate from request(), which asks about one track and
    // picks on their behalf: here the choosing is the point, so every
    // candidate comes back rather than the best one.
    void search(quint64 requestId, const QString& query);
    void cancelSearch(quint64 requestId);

    // LRCLIB asks callers to identify themselves; this is what goes into the
    // User-Agent header.
    [[nodiscard]] static QString userAgent();

signals:
    void searchFinished(quint64 requestId, const QList<LrclibCandidate>& candidates);
    void searchFailed(quint64 requestId, const core::StatusEvent& status);

private:
    struct Pending;

    void sendExactLookup(quint64 requestId);
    void sendSearch(quint64 requestId);

    // Sends the request that just failed once more, if it has not been
    // tried again already. Answers whether it did, so the caller knows
    // whether to give up.
    [[nodiscard]] bool retryTransientFailure(quint64 requestId, bool searchStep);
    void finishWithCandidates(quint64 requestId, const QList<LrclibCandidate>& candidates);
    void failRequest(quint64 requestId, const QString& detail);
    void forget(quint64 requestId);

    [[nodiscard]] QNetworkReply* send(const QString& path,
                                      const QList<QPair<QString, QString>>& query);

    QString m_baseUrl;
    std::unique_ptr<QNetworkAccessManager> m_network;

    // Move-only values, so not a QHash: every mutating call on a Qt container
    // may detach, and detaching copies.
    std::map<quint64, std::unique_ptr<Pending>> m_pending;

    // Kept apart from the lookups above: a search is the user waiting, and
    // cancelling the song's lookup must not cancel what they asked for.
    std::map<quint64, QNetworkReply*> m_searches;
};

}  // namespace lw::lyrics
