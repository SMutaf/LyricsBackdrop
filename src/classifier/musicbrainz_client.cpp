#include "classifier/musicbrainz_client.h"

#include "classifier/musicbrainz_response.h"
#include "core/i_clock.h"

#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

#include <utility>

namespace lw::classifier {
namespace {

Q_LOGGING_CATEGORY(logMusicBrainz, "lw.classifier.musicbrainz")

const QString kDefaultBaseUrl = QStringLiteral("https://musicbrainz.org");
const QString kRecordingPath = QStringLiteral("/ws/2/recording");

// Lucene syntax, with the quotes that keep a multi-word value together.
[[nodiscard]] QString buildQuery(const QString& artist, const QString& title) {
    const auto quote = [](const QString& value) {
        QString escaped = value;
        escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
        escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));
        return QStringLiteral("\"%1\"").arg(escaped);
    };

    if (artist.isEmpty()) {
        return QStringLiteral("recording:%1").arg(quote(title));
    }
    return QStringLiteral("recording:%1 AND artist:%2").arg(quote(title), quote(artist));
}

}  // namespace

// A lookup that is either waiting for its turn under the rate limit, or
// waiting for an answer.
struct MusicBrainzClient::Pending {
    QString artist;
    QString title;
    QTimer turn;
    QNetworkReply* reply = nullptr;
};

MusicBrainzClient::MusicBrainzClient(const core::IClock& clock, QObject* parent)
    : MusicBrainzClient(clock, kDefaultBaseUrl, parent) {}

MusicBrainzClient::MusicBrainzClient(const core::IClock& clock, QString baseUrl, QObject* parent)
    : IMusicLookup(parent), m_clock(clock), m_baseUrl(std::move(baseUrl)),
      m_network(std::make_unique<QNetworkAccessManager>()), m_throttle(kMinimumIntervalMs) {
    if (m_baseUrl.endsWith(QLatin1Char('/'))) {
        m_baseUrl.chop(1);
    }
}

MusicBrainzClient::~MusicBrainzClient() {
    for (auto pending = m_pending.begin(); pending != m_pending.end(); ++pending) {
        if (pending->second->reply != nullptr) {
            pending->second->reply->disconnect(this);
            pending->second->reply->abort();
        }
    }
    m_pending.clear();
}

QString MusicBrainzClient::userAgent() {
    // MusicBrainz requires an application name, a version and a way to get in
    // touch; a request without one may be refused.
    return QStringLiteral("lyrics-wallpaper/%1 (https://github.com/SMutaf/lyrics-wallpaper)")
        .arg(QStringLiteral(LW_VERSION));
}

int MusicBrainzClient::pendingCount() const {
    return static_cast<int>(m_pending.size());
}

void MusicBrainzClient::lookup(quint64 requestId, const QString& artist, const QString& title) {
    cancel(requestId);

    if (title.isEmpty()) {
        emit lookupFinished(requestId, false);
        return;
    }

    auto pending = std::make_unique<Pending>();
    pending->artist = artist;
    pending->title = title;
    pending->turn.setSingleShot(true);

    Pending* raw = pending.get();
    connect(&raw->turn, &QTimer::timeout, this, [this, requestId] { send(requestId); });

    m_pending.emplace(requestId, std::move(pending));

    // Its place in the queue, which is what keeps the service's rate limit.
    const qint64 waitMs = m_throttle.reserveMs(m_clock.nowMs());
    if (waitMs <= 0) {
        send(requestId);
        return;
    }

    qCDebug(logMusicBrainz) << "waiting" << waitMs << "ms for the rate limit";
    raw->turn.start(static_cast<int>(waitMs));
}

void MusicBrainzClient::cancel(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    pending->second->turn.stop();
    if (pending->second->reply != nullptr) {
        // An aborted reply still finishes, and its answer is no longer wanted.
        pending->second->reply->disconnect(this);
        pending->second->reply->abort();
    }

    m_pending.erase(pending);
}

void MusicBrainzClient::send(quint64 requestId) {
    const auto pending = m_pending.find(requestId);
    if (pending == m_pending.end()) {
        return;
    }

    QUrl url(m_baseUrl + kRecordingPath);
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("query"),
                       buildQuery(pending->second->artist, pending->second->title));
    query.addQueryItem(QStringLiteral("fmt"), QStringLiteral("json"));
    query.addQueryItem(QStringLiteral("limit"), QStringLiteral("5"));
    url.setQuery(query);

    QNetworkRequest networkRequest(url);
    networkRequest.setHeader(QNetworkRequest::UserAgentHeader, userAgent());
    networkRequest.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                                QNetworkRequest::NoLessSafeRedirectPolicy);
    networkRequest.setTransferTimeout(kTimeoutMs);

    qCDebug(logMusicBrainz) << "GET" << url.toString();
    QNetworkReply* reply = m_network->get(networkRequest);
    pending->second->reply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, requestId, reply] {
        reply->deleteLater();

        if (m_pending.find(requestId) == m_pending.end()) {
            return;  // cancelled while in flight
        }

        if (reply->error() != QNetworkReply::NoError) {
            // Nothing was learned. Saying "no such recording" here would turn
            // an outage into a verdict.
            qCDebug(logMusicBrainz) << "lookup failed:" << reply->errorString();
            forget(requestId);
            emit lookupFailed(requestId);
            return;
        }

        const QList<MusicBrainzRecording> recordings = parseMusicBrainzRecordings(reply->readAll());

        forget(requestId);
        emit lookupFinished(requestId, hasConfidentMatch(recordings));
    });
}

void MusicBrainzClient::forget(quint64 requestId) {
    m_pending.erase(requestId);
}

}  // namespace lw::classifier
