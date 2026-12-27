#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

namespace lw::app {

// Whether there is a newer version of the application to be had.
//
// It asks GitHub for the latest release, once a day, and says so when that is
// newer than this one. Nothing is fetched and nothing is installed: where to
// get it is a page, and going there is up to the user. The question carries
// this version's number and nothing about the user or their music.
class UpdateCheck : public QObject {
    Q_OBJECT

public:
    // Not at once: a computer that has just been started has better things to
    // do, and often no network yet.
    static constexpr int kFirstAskMs = 30 * 1000;

    // How often it is considered, and how long an answer holds. Apart, so
    // that a computer that slept through the hour, or was without a network,
    // is only an hour late.
    static constexpr int kConsiderEveryMs = 60 * 60 * 1000;
    static constexpr int kAnswerHoldsHours = 24;

    static constexpr int kTimeoutMs = 10 * 1000;

    explicit UpdateCheck(QObject* parent = nullptr);

    // Where to ask, and the version to hold the answer against.
    UpdateCheck(QUrl address, QString current, QObject* parent = nullptr);
    ~UpdateCheck() override;

    void setEnabled(bool enabled);
    [[nodiscard]] bool isEnabled() const;

    // Asks now, whatever was answered before.
    void ask();

    // The newer version, as in "1.2.0", or empty while none is known of.
    [[nodiscard]] QString newVersion() const;

    // Where it is to be had. Always a page of this application's own.
    [[nodiscard]] QUrl page() const;

signals:
    void newVersionFound(const QString& version);

private:
    void consider();
    void read(const QByteArray& answer);

    QUrl m_address;
    QString m_current;
    std::unique_ptr<QNetworkAccessManager> m_network;
    QNetworkReply* m_reply = nullptr;
    QTimer m_first;
    QTimer m_timer;
    QDateTime m_answered;
    QString m_newVersion;
    QUrl m_page;
};

}  // namespace lw::app
