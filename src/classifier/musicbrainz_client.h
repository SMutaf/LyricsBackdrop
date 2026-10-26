#pragma once

#include "classifier/i_music_lookup.h"
#include "classifier/request_throttle.h"

#include <QObject>
#include <QString>
#include <QtGlobal>

#include <map>
#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

namespace lw::core {
class IClock;
}  // namespace lw::core

namespace lw::classifier {

// Asks MusicBrainz whether a recording by this artist and title exists.
//
// MusicBrainz asks applications for two things in return for using it: no
// more than one request a second, and a User-Agent that says who is calling.
// Both are honoured here. A burst of lookups is spaced out rather than
// refused, so a user skipping through a playlist still gets answers, just
// more slowly.
class MusicBrainzClient final : public IMusicLookup {
    Q_OBJECT

public:
    // The rate the service asks callers to keep to.
    static constexpr qint64 kMinimumIntervalMs = 1000;
    static constexpr int kTimeoutMs = 5000;

    // The clock paces the requests and must outlive this object.
    explicit MusicBrainzClient(const core::IClock& clock, QObject* parent = nullptr);
    MusicBrainzClient(const core::IClock& clock, QString baseUrl, QObject* parent);
    ~MusicBrainzClient() override;

    void lookup(quint64 requestId, const QString& artist, const QString& title) override;
    void cancel(quint64 requestId) override;

    [[nodiscard]] static QString userAgent();

    // How many lookups are waiting, either for their turn or for an answer.
    [[nodiscard]] int pendingCount() const;

private:
    struct Pending;

    void send(quint64 requestId);
    void forget(quint64 requestId);

    const core::IClock& m_clock;
    QString m_baseUrl;
    std::unique_ptr<QNetworkAccessManager> m_network;
    RequestThrottle m_throttle;

    // Move-only values, so not a Qt container: those copy when they detach.
    std::map<quint64, std::unique_ptr<Pending>> m_pending;
};

}  // namespace lw::classifier
