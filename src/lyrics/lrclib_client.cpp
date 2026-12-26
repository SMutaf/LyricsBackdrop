#include "lyrics/lrclib_client.h"

#include "core/status_event.h"
#include "core/track_info.h"
#include "lyrics/title_normalizer.h"

#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

#include <utility>

namespace lw::lyrics {
namespace {

Q_LOGGING_CATEGORY(logLrclib, "lw.lyrics.lrclib")

const QString kDefaultBaseUrl = QStringLiteral("https://lrclib.net");
const QString kGetPath = QStringLiteral("/api/get");
const QString kSearchPath = QStringLiteral("/api/search");

// A reply the service produced itself, rejecting or not recognising the
// query. It means this lookup found nothing, not that the service is down,
// and the difference matters: an outage must never be recorded as "this song
// has no lyrics". Being told to wait (408, 429) is no answer either.
[[nodiscard]] bool isAnsweredByService(QNetworkReply* reply) {
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    return status >= 400 && status < 500 && status != 408 && status != 429;
}

// Over HTTP/2 there are no reason phrases, so Qt's own message ends in
// "server replied: " with nothing after it. On its own that is useless in a
// report; what is needed is the kind of failure and what the service said.
[[nodiscard]] QString describeFailure(QNetworkReply* reply) {
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray body = reply->readAll().left(200);

    return QStringLiteral("%1 (error %2, HTTP %3%4)")
        .arg(reply->errorString())
        .arg(static_cast<int>(reply->error()))
        .arg(status)
        .arg(body.isEmpty() ? QString{}
                            : QStringLiteral(", body: %1").arg(QString::fromUtf8(body)));
}

}  // namespace

// What a lookup is waiting for. A lookup is two requests at most: the exact
// match, then the search it falls back to.
struct LrclibClient::Pending {
    core::TrackInfo track;
    NormalizedTrack normalized;
    QNetworkReply* reply = nullptr;
    QTimer timeout;
    bool searched = false;

    // An exact match that has the words but not when they are sung. It is the
    // answer if the search finds nothing better.
    LrclibCandidate untimed;

    // One retry per lookup, not per request: two steps each retrying
    // would put a quarter of a minute between a song starting and its
    // words appearing.
    bool retried = false;
};

LrclibClient::LrclibClient(QObject* parent) : LrclibClient(kDefaultBaseUrl, parent) {}

LrclibClient::LrclibClient(QString baseUrl, QObject* parent)
    : core::ILyricsProvider(parent), m_baseUrl(std::move(baseUrl)),
      m_network(std::make_unique<QNetworkAccessManager>()) {
    if (m_baseUrl.endsWith(QLatin1Char('/'))) {
        m_baseUrl.chop(1);
    }
}

LrclibClient::~LrclibClient() {
    // Replies hold a pointer to this object through their connections, so
    // nothing may be left in flight.
    for (auto pending = m_pending.begin(); pending != m_pending.end(); ++pending) {
        if (pending->second->reply != nullptr) {
            pending->second->reply->disconnect(this);
            pending->second->reply->abort();
        }
    }
    m_pending.clear();
}

QString LrclibClient::id() const {
    return QString::fromUtf8(kLrclibProviderId);
}

QString LrclibClient::userAgent() {
    // LRCLIB asks that applications say who they are and where to find them.
    return QStringLiteral("LyricsBackdrop/%1 (https://github.com/SMutaf/LyricsBackdrop)")
        .arg(QStringLiteral(LW_VERSION));
}

void LrclibClient::request(quint64 requestId, const core::TrackInfo& track) {
    cancel(requestId);

    auto pending = std::make_unique<Pending>();
    pending->track = track;
    pending->normalized = normalize(track);

    if (pending->normalized.title.isEmpty()) {
        // Without a title there is nothing to ask for, and an empty query
        // would only waste a request.
        emit resultReady(requestId, core::LyricsResult::notFound(id()));
        return;
    }

    pending->timeout.setSingleShot(true);
    pending->timeout.setInterval(kTimeoutMs);
    Pending* raw = pending.get();
    connect(&raw->timeout, &QTimer::timeout, this, [this, requestId] {
        const auto pendingEntry = m_pending.find(requestId);
        if (pendingEntry == m_pending.end()) {
            return;
        }
        if (pendingEntry->second->reply != nullptr) {
            pendingEntry->second->reply->abort();
        }
        failRequest(requestId,
                    QStringLiteral("LRCLIB did not answer within %1 ms").arg(kTimeoutMs));
    });

    const bool canMatchExactly = !pending->normalized.artist.isEmpty();
    m_pending.emplace(requestId, std::move(pending));

    // The exact endpoint needs an artist. Without one, searching is the only
    // thing worth asking for.
    if (canMatchExactly) {
        sendExactLookup(requestId);
    } else {
        sendSearch(requestId);
    }
}

void LrclibClient::cancel(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    if (pending->second->reply != nullptr) {
        // Disconnect first: an aborted reply still finishes, and the answer is
        // no longer wanted.
        pending->second->reply->disconnect(this);
        pending->second->reply->abort();
    }

    m_pending.erase(pending);
}

QNetworkReply* LrclibClient::send(const QString& path,
                                  const QList<QPair<QString, QString>>& query) {
    QUrl url(m_baseUrl + path);
    QUrlQuery urlQuery;
    for (const auto& [key, value] : query) {
        if (!value.isEmpty()) {
            urlQuery.addQueryItem(key, value);
        }
    }
    url.setQuery(urlQuery);

    QNetworkRequest networkRequest(url);
    networkRequest.setHeader(QNetworkRequest::UserAgentHeader, userAgent());
    networkRequest.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                                QNetworkRequest::NoLessSafeRedirectPolicy);
    networkRequest.setTransferTimeout(kTimeoutMs);

    qCDebug(logLrclib) << "GET" << url.toString();
    return m_network->get(networkRequest);
}

void LrclibClient::sendExactLookup(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    const NormalizedTrack& track = pending->second->normalized;
    const QString durationSeconds =
        track.durationMs > 0 ? QString::number(track.durationMs / 1000) : QString{};

    QNetworkReply* reply = send(kGetPath,
                                {{QStringLiteral("track_name"), track.title},
                                 {QStringLiteral("artist_name"), track.artist},
                                 {QStringLiteral("album_name"), track.album},
                                 {QStringLiteral("duration"), durationSeconds}});

    pending->second->reply = reply;
    pending->second->timeout.start();

    connect(reply, &QNetworkReply::finished, this, [this, requestId, reply] {
        reply->deleteLater();

        const auto entry = m_pending.find(requestId);
        if (entry == m_pending.end()) {
            return;  // cancelled while in flight
        }
        entry->second->reply = nullptr;

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            return;  // the timeout handler has already answered
        }

        if (reply->error() == QNetworkReply::NoError) {
            const LrclibCandidate candidate = parseLrclibCandidate(reply->readAll());
            if (candidate.hasLyrics() && !candidate.instrumental) {
                if (!candidate.syncedLyrics.isEmpty()) {
                    finishWithCandidates(requestId, {candidate});
                    return;
                }
                entry->second->untimed = candidate;
            }
        } else if (!isAnsweredByService(reply)) {
            const QString detail = describeFailure(reply);
            if (retryTransientFailure(requestId, false)) {
                return;
            }

            entry->second->timeout.stop();
            failRequest(requestId, detail);
            return;
        }

        // Either LRCLIB has no exact match, or the one it has carries nothing
        // to show or no times. A song is often there several times over, and
        // only some of them timed, so searching is the second chance.
        sendSearch(requestId);
    });
}

void LrclibClient::sendSearch(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    if (pending->second->searched) {
        pending->second->timeout.stop();
        emit resultReady(requestId, core::LyricsResult::notFound(id()));
        forget(requestId);
        return;
    }
    pending->second->searched = true;

    const NormalizedTrack& track = pending->second->normalized;
    QNetworkReply* reply = send(kSearchPath,
                                {{QStringLiteral("track_name"), track.title},
                                 {QStringLiteral("artist_name"), track.artist}});

    pending->second->reply = reply;

    // Restarted, not merely started: each request is allowed the whole
    // budget. Letting the search inherit whatever the exact lookup left of
    // it meant that a slow first request gave the second almost no time, and
    // the search is the step that finds the lyrics for a track whose
    // metadata does not match exactly.
    pending->second->timeout.start();

    connect(reply, &QNetworkReply::finished, this, [this, requestId, reply] {
        reply->deleteLater();

        const auto entry = m_pending.find(requestId);
        if (entry == m_pending.end()) {
            return;
        }
        entry->second->reply = nullptr;
        entry->second->timeout.stop();

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            return;
        }

        if (reply->error() != QNetworkReply::NoError && !isAnsweredByService(reply)) {
            const QString detail = describeFailure(reply);
            if (retryTransientFailure(requestId, true)) {
                return;
            }

            failRequest(requestId, detail);
            return;
        }

        QList<LrclibCandidate> candidates = parseLrclibCandidates(reply->readAll());
        if (entry->second->untimed.hasLyrics()) {
            candidates.prepend(entry->second->untimed);
        }
        finishWithCandidates(requestId, candidates);
    });
}

bool LrclibClient::retryTransientFailure(quint64 requestId, bool searchStep) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end() || pending->second->retried) {
        return false;
    }

    pending->second->retried = true;

    // Stopped for the pause and restarted by whichever sender runs next, so
    // the wait is not charged against the request that follows it.
    pending->second->timeout.stop();

    qCDebug(logLrclib) << "retrying request" << requestId << "in" << kRetryDelayMs << "ms";

    QTimer::singleShot(kRetryDelayMs, this, [this, requestId, searchStep] {
        const auto waiting = m_pending.find(requestId);
        if (waiting == m_pending.end()) {
            return;  // the track changed while waiting
        }

        if (searchStep) {
            // sendSearch() refuses a second search, because reaching it
            // twice is how a lookup reports that it found nothing. This is
            // the same search again rather than the next step, so that
            // record is cleared first.
            waiting->second->searched = false;
            sendSearch(requestId);
        } else {
            sendExactLookup(requestId);
        }
    });

    return true;
}

void LrclibClient::finishWithCandidates(quint64 requestId,
                                        const QList<LrclibCandidate>& candidates) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    const qint64 durationMs = pending->second->normalized.durationMs;
    pending->second->timeout.stop();

    // Where the player does not say how long the song is, the exact match
    // does, and keeps the times of another recording away from it.
    const int chosen = chooseLrclibCandidate(
        candidates, durationMs > 0 ? durationMs : pending->second->untimed.durationMs);
    if (chosen < 0) {
        emit resultReady(requestId, core::LyricsResult::notFound(id()));
        forget(requestId);
        return;
    }

    const core::LyricsResult result = toLyricsResult(candidates.at(chosen), durationMs);
    forget(requestId);
    emit resultReady(requestId, result);
}

void LrclibClient::failRequest(quint64 requestId, const QString& detail) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    if (pending->second->untimed.hasLyrics()) {
        // Only the search for something better failed.
        qCDebug(logLrclib) << "no search for a timed version:" << detail;
        finishWithCandidates(requestId, {pending->second->untimed});
        return;
    }

    core::StatusEvent status;
    status.kind = core::StatusKind::NetworkUnavailable;
    status.track = pending->second->track;
    status.detail = detail;

    qCWarning(logLrclib) << "lookup failed:" << detail;

    forget(requestId);
    emit requestFailed(requestId, status);
}

void LrclibClient::forget(quint64 requestId) {
    m_pending.erase(requestId);
}

}  // namespace lw::lyrics
