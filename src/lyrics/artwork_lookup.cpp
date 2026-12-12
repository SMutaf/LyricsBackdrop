#include "lyrics/artwork_lookup.h"

#include "lyrics/title_normalizer.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>

namespace lw::lyrics {

namespace {

constexpr int kTimeoutMs = 8000;

// The largest picture worth keeping: a cover is a few hundred kilobytes.
constexpr qint64 kMaxImageBytes = 8 * 1024 * 1024;

// Letters and digits only, so that punctuation, spacing and case do not
// stand between two spellings of the same name.
QString bare(const QString& text) {
    QString out;
    out.reserve(text.size());
    for (const QChar c : text.toCaseFolded()) {
        if (c.isLetterOrNumber()) {
            out.append(c);
        }
    }
    return out;
}

// Whether two names are the same one: either holds the other, once both are
// bare. "Song" and "Song (Remastered)" are; "Song" and "Other" are not.
bool sameName(const QString& ours, const QString& theirs) {
    const QString a = bare(ours);
    const QString b = bare(theirs);
    if (a.isEmpty() || b.isEmpty()) {
        return false;
    }
    return a.contains(b) || b.contains(a);
}

}  // namespace

ArtworkLookup::ArtworkLookup(QObject* parent)
    : QObject(parent), m_network(std::make_unique<QNetworkAccessManager>()) {}

ArtworkLookup::~ArtworkLookup() {
    stop();
}

QUrl ArtworkLookup::coverFrom(const QByteArray& answer,
                              const QString& title,
                              const QString& artist,
                              int side,
                              const QString& album,
                              bool* onAlbum) {
    if (onAlbum != nullptr) {
        *onAlbum = false;
    }

    const QJsonArray results =
        QJsonDocument::fromJson(answer).object().value(QStringLiteral("results")).toArray();

    const QString wantedTitle = normalizeTitle(title);
    const QString wantedArtist = normalizeArtist(artist);
    const QString wantedAlbum = normalizeTitle(album);

    // The search gives a small picture whose address says its size; the
    // same address with another size gives that size instead.
    const auto sized = [side](QString small) -> QUrl {
        static const QRegularExpression size(QStringLiteral("/\\d+x\\d+(bb)?\\.(jpg|png)$"));
        small.replace(size, QStringLiteral("/%1x%1bb.jpg").arg(side));
        const QUrl url(small);
        return url.isValid() && url.scheme() == QStringLiteral("https") ? url : QUrl{};
    };

    QUrl first;
    for (const QJsonValue& value : results) {
        const QJsonObject result = value.toObject();

        const QString theirTitle = result.value(QStringLiteral("trackName")).toString();
        const QString theirArtist = result.value(QStringLiteral("artistName")).toString();
        if (!sameName(wantedTitle, normalizeTitle(theirTitle))
            || !sameName(wantedArtist, theirArtist)) {
            continue;
        }

        const QUrl url = sized(result.value(QStringLiteral("artworkUrl100")).toString());
        if (url.isEmpty()) {
            continue;
        }

        const QString theirAlbum = result.value(QStringLiteral("collectionName")).toString();
        if (!wantedAlbum.isEmpty() && sameName(wantedAlbum, normalizeTitle(theirAlbum))) {
            if (onAlbum != nullptr) {
                *onAlbum = true;
            }
            return url;
        }
        if (first.isEmpty()) {
            first = url;
        }
    }

    return first;
}

void ArtworkLookup::find(const core::TrackInfo& track) {
    stop();
    m_track = track;

    if (track.title.trimmed().isEmpty() || track.artist.trimmed().isEmpty()) {
        return;
    }

    QUrl url(QStringLiteral("https://itunes.apple.com/search"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("term"),
                       normalizeArtist(track.artist) + QLatin1Char(' ')
                           + normalizeTitle(track.title));
    query.addQueryItem(QStringLiteral("entity"), QStringLiteral("song"));
    query.addQueryItem(QStringLiteral("limit"), QStringLiteral("10"));
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setTransferTimeout(kTimeoutMs);

    m_reply = m_network->get(request);
    QNetworkReply* reply = m_reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply] { searched(reply); });
}

void ArtworkLookup::stop() {
    if (m_reply != nullptr) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
    }
    m_reply = nullptr;
}

void ArtworkLookup::searched(QNetworkReply* reply) {
    reply->deleteLater();
    if (reply != m_reply) {
        return;
    }
    m_reply = nullptr;

    if (reply->error() != QNetworkReply::NoError) {
        return;
    }

    const QUrl cover =
        coverFrom(reply->readAll(), m_track.title, m_track.artist, kSide, m_track.album, &m_onAlbum);
    if (cover.isEmpty()) {
        return;
    }

    QNetworkRequest request(cover);
    request.setTransferTimeout(kTimeoutMs);

    m_reply = m_network->get(request);
    QNetworkReply* next = m_reply;
    connect(next, &QNetworkReply::finished, this, [this, next] { fetched(next); });
}

void ArtworkLookup::fetched(QNetworkReply* reply) {
    reply->deleteLater();
    if (reply != m_reply) {
        return;
    }
    m_reply = nullptr;

    if (reply->error() != QNetworkReply::NoError) {
        return;
    }

    const QByteArray image = reply->read(kMaxImageBytes);
    if (!image.isEmpty()) {
        emit found(m_track, image, m_onAlbum);
    }
}

}  // namespace lw::lyrics
