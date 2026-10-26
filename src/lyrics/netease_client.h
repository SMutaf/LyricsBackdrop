#pragma once

#include "core/i_lyrics_provider.h"
#include "lyrics/netease_response.h"
#include "lyrics/title_normalizer.h"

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

// Looks lyrics up on NetEase Cloud Music.
//
// This is not a documented interface. It is the one the website itself calls,
// it carries no promise that it will keep working, and it can answer
// differently depending on where the request comes from. It earns its place
// by holding timed lyrics for a great many songs that LRCLIB does not, and
// everything that depends on it is written so that it going away costs
// nothing but the songs only it had.
//
// A lookup is two requests: a search, then the lyrics for whichever result
// fits the track. Both are needed because the service has no way to ask for a
// song by name and artist in one go.
class NeteaseClient final : public core::ILyricsProvider {
    Q_OBJECT

public:
    static constexpr int kTimeoutMs = 5000;

    // How many search results to weigh. Enough to get past the covers and
    // the karaoke versions, few enough to keep the answer small.
    static constexpr int kSearchLimit = 10;

    // The default points at the public instance.
    explicit NeteaseClient(QObject* parent = nullptr);
    NeteaseClient(QString baseUrl, QObject* parent);
    ~NeteaseClient() override;

    [[nodiscard]] QString id() const override;

    void request(quint64 requestId, const core::TrackInfo& track) override;
    void cancel(quint64 requestId) override;

    // The service answers differently, or not at all, without a browser-like
    // caller, so this says what one would say.
    [[nodiscard]] static QString userAgent();

private:
    struct Pending;

    void sendSearch(quint64 requestId);
    void sendLyrics(quint64 requestId, const NeteaseSong& song);
    void failRequest(quint64 requestId, const QString& detail);
    void finishWithNothing(quint64 requestId);
    void forget(quint64 requestId);

    [[nodiscard]] QNetworkReply* send(const QString& path,
                                      const QList<QPair<QString, QString>>& query);

    QString m_baseUrl;
    std::unique_ptr<QNetworkAccessManager> m_network;

    // Move-only values, so not a QHash: every mutating call on a Qt container
    // may detach, and detaching copies.
    std::map<quint64, std::unique_ptr<Pending>> m_pending;
};

}  // namespace lw::lyrics
