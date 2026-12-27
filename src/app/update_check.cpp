#include "app/update_check.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QVersionNumber>

#include <utility>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logUpdates, "lw.app.updates")

const QString kHome = QStringLiteral("https://github.com/SMutaf/LyricsBackdrop");
const QString kLatest =
    QStringLiteral("https://api.github.com/repos/SMutaf/LyricsBackdrop/releases/latest");

// What a release is called, without the letter in front that tags have.
[[nodiscard]] QVersionNumber versionIn(QString name) {
    name = name.trimmed();
    if (name.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        name.remove(0, 1);
    }
    return QVersionNumber::fromString(name);
}

}  // namespace

UpdateCheck::UpdateCheck(QObject* parent)
    : UpdateCheck(QUrl(kLatest), QStringLiteral(LW_VERSION), parent) {}

UpdateCheck::UpdateCheck(QUrl address, QString current, QObject* parent)
    : QObject(parent), m_address(std::move(address)), m_current(std::move(current)),
      m_network(std::make_unique<QNetworkAccessManager>()),
      m_page(kHome + QStringLiteral("/releases/latest")) {
    m_first.setSingleShot(true);
    m_first.setInterval(kFirstAskMs);
    m_timer.setTimerType(Qt::VeryCoarseTimer);
    m_timer.setInterval(kConsiderEveryMs);
    connect(&m_first, &QTimer::timeout, this, &UpdateCheck::consider);
    connect(&m_timer, &QTimer::timeout, this, &UpdateCheck::consider);
}

UpdateCheck::~UpdateCheck() {
    if (m_reply != nullptr) {
        m_reply->disconnect(this);
        m_reply->abort();
    }
}

void UpdateCheck::setEnabled(bool enabled) {
    if (enabled == isEnabled()) {
        return;
    }

    if (enabled) {
        m_first.start();
        m_timer.start();
    } else {
        m_first.stop();
        m_timer.stop();
    }
}

bool UpdateCheck::isEnabled() const {
    return m_timer.isActive();
}

QString UpdateCheck::newVersion() const {
    return m_newVersion;
}

QUrl UpdateCheck::page() const {
    return m_page;
}

void UpdateCheck::consider() {
    // By the clock on the wall, which goes on while the computer sleeps.
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (!m_answered.isValid() || m_answered.addSecs(kAnswerHoldsHours * 3600) <= now) {
        ask();
    }
}

void UpdateCheck::ask() {
    if (m_reply != nullptr) {
        return;
    }

    QNetworkRequest request(m_address);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("LyricsBackdrop/%1 (%2)").arg(m_current, kHome));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(kTimeoutMs);

    m_reply = m_network->get(request);
    connect(m_reply, &QNetworkReply::finished, this, [this] {
        QNetworkReply* reply = std::exchange(m_reply, nullptr);
        reply->deleteLater();

        // Nobody is told of a question that failed: it is asked again within
        // the hour, and nothing the user is doing depends on it.
        if (reply->error() != QNetworkReply::NoError) {
            qCDebug(logUpdates) << "no answer:" << reply->errorString();
            return;
        }

        m_answered = QDateTime::currentDateTimeUtc();
        read(reply->readAll());
    });
}

void UpdateCheck::read(const QByteArray& answer) {
    const QJsonObject release = QJsonDocument::fromJson(answer).object();
    const QVersionNumber latest = versionIn(release.value(QStringLiteral("tag_name")).toString());
    if (latest.isNull() || latest <= versionIn(m_current)) {
        return;
    }

    // Only ever a page of ours, whatever the answer says.
    const QString page = release.value(QStringLiteral("html_url")).toString();
    if (page.startsWith(kHome + QLatin1Char('/'))) {
        m_page = QUrl(page);
    }

    const QString version = latest.toString();
    if (version == m_newVersion) {
        return;
    }

    m_newVersion = version;
    qCInfo(logUpdates) << "version" << version << "is out; this is" << m_current;
    emit newVersionFound(version);
}

}  // namespace lw::app
