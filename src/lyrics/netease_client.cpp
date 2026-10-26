#include "lyrics/netease_client.h"

#include "core/status_event.h"
#include "core/track_info.h"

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

Q_LOGGING_CATEGORY(logNetease, "lw.lyrics.netease")

const QString kDefaultBaseUrl = QStringLiteral("https://music.163.com");
const QString kSearchPath = QStringLiteral("/api/search/get");
const QString kLyricPath = QStringLiteral("/api/song/lyric");

// A reply the service produced itself, rejecting or not recognising the
// query. It means this lookup found nothing, not that the service is down,
// and the difference matters: an outage must never be recorded as "this song
// has no lyrics".
[[nodiscard]] bool isAnsweredByService(QNetworkReply* reply) {
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    return status >= 400 && status < 500;
}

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

// What a lookup is waiting for. A lookup is two requests: the search, then
// the lyrics of whichever result fitted.
struct NeteaseClient::Pending {
    core::TrackInfo track;
    NormalizedTrack normalized;
    NeteaseSong song;
    QNetworkReply* reply = nullptr;
    QTimer timeout;
};

NeteaseClient::NeteaseClient(QObject* parent) : NeteaseClient(kDefaultBaseUrl, parent) {}

NeteaseClient::NeteaseClient(QString baseUrl, QObject* parent)
    : core::ILyricsProvider(parent), m_baseUrl(std::move(baseUrl)),
      m_network(std::make_unique<QNetworkAccessManager>()) {
    if (m_baseUrl.endsWith(QLatin1Char('/'))) {
        m_baseUrl.chop(1);
    }
}

NeteaseClient::~NeteaseClient() {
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

QString NeteaseClient::id() const {
    return QString::fromUtf8(kNeteaseProviderId);
}

QString NeteaseClient::userAgent() {
    // Deliberately a browser's. The service answers a caller that does not
    // look like one differently, or not at all.
    return QStringLiteral("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                          "(KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
}

void NeteaseClient::request(quint64 requestId, const core::TrackInfo& track) {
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
        const auto entry = m_pending.find(requestId);
        if (entry == m_pending.end()) {
            return;
        }
        if (entry->second->reply != nullptr) {
            entry->second->reply->abort();
        }
        failRequest(requestId,
                    QStringLiteral("NetEase did not answer within %1 ms").arg(kTimeoutMs));
    });

    m_pending.emplace(requestId, std::move(pending));
    sendSearch(requestId);
}

void NeteaseClient::cancel(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    if (pending->second->reply != nullptr) {
        // Disconnected first: an aborted reply still finishes, and the answer
        // is no longer wanted.
        pending->second->reply->disconnect(this);
        pending->second->reply->abort();
    }

    m_pending.erase(pending);
}

QNetworkReply* NeteaseClient::send(const QString& path,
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

    // Without this the service treats the request as coming from nowhere and
    // answers with an error page.
    networkRequest.setRawHeader(QByteArrayLiteral("Referer"),
                                QByteArrayLiteral("https://music.163.com/"));
    networkRequest.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                                QNetworkRequest::NoLessSafeRedirectPolicy);
    networkRequest.setTransferTimeout(kTimeoutMs);

    qCDebug(logNetease) << "GET" << url.toString();
    return m_network->get(networkRequest);
}

void NeteaseClient::sendSearch(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    const NormalizedTrack& track = pending->second->normalized;

    // One free text field, so the artist goes in beside the title rather
    // than in a field of its own.
    const QString terms = track.artist.isEmpty()
                              ? track.title
                              : QStringLiteral("%1 %2").arg(track.title, track.artist);

    QNetworkReply* reply = send(kSearchPath,
                                {{QStringLiteral("s"), terms},
                                 {QStringLiteral("type"), QStringLiteral("1")},
                                 {QStringLiteral("limit"), QString::number(kSearchLimit)}});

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

        if (reply->error() != QNetworkReply::NoError && !isAnsweredByService(reply)) {
            entry->second->timeout.stop();
            failRequest(requestId, describeFailure(reply));
            return;
        }

        const QList<NeteaseSong> songs = parseNeteaseSongs(reply->readAll());
        const NormalizedTrack& track = entry->second->normalized;
        const int chosen = chooseNeteaseSong(songs, track.title, track.durationMs);

        if (chosen < 0) {
            finishWithNothing(requestId);
            return;
        }

        sendLyrics(requestId, songs.at(chosen));
    });
}

void NeteaseClient::sendLyrics(quint64 requestId, const NeteaseSong& song) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    pending->second->song = song;

    QNetworkReply* reply = send(kLyricPath,
                                {{QStringLiteral("id"), QString::number(song.id)},
                                 {QStringLiteral("lv"), QStringLiteral("1")},
                                 {QStringLiteral("kv"), QStringLiteral("1")},
                                 {QStringLiteral("tv"), QStringLiteral("-1")}});

    pending->second->reply = reply;

    // Restarted, not merely started: each request is allowed the whole
    // budget, so a slow search cannot leave the fetch that follows it with
    // almost no time.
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
            failRequest(requestId, describeFailure(reply));
            return;
        }

        const QString lrc = parseNeteaseLyrics(reply->readAll());
        const core::LyricsResult result =
            toNeteaseResult(entry->second->song, lrc, entry->second->normalized.durationMs);

        forget(requestId);
        emit resultReady(requestId, result);
    });
}

void NeteaseClient::finishWithNothing(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    pending->second->timeout.stop();
    forget(requestId);
    emit resultReady(requestId, core::LyricsResult::notFound(id()));
}

void NeteaseClient::failRequest(quint64 requestId, const QString& detail) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    core::StatusEvent status;
    status.kind = core::StatusKind::NetworkUnavailable;
    status.track = pending->second->track;
    status.detail = detail;

    qCWarning(logNetease) << "lookup failed:" << detail;

    forget(requestId);
    emit requestFailed(requestId, status);
}

void NeteaseClient::forget(quint64 requestId) {
    m_pending.erase(requestId);
}

}  // namespace lw::lyrics
