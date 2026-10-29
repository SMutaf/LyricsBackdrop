#include "app/artwork_file.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QLoggingCategory>

#include <utility>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logArtwork, "lw.app.artwork")

// The two names, used in turn.
[[nodiscard]] QString nameFor(int turn) {
    return turn % 2 == 0 ? QStringLiteral("artwork-a") : QStringLiteral("artwork-b");
}

// What the bytes are, as a picture. Written with the suffix the bytes say
// they are, because a view decides how to read a file by its name.
[[nodiscard]] QString suffixFor(const QByteArray& imageData) {
    if (imageData.startsWith(QByteArrayLiteral("\x89PNG"))) {
        return QStringLiteral("png");
    }
    if (imageData.startsWith(QByteArrayLiteral("GIF8"))) {
        return QStringLiteral("gif");
    }
    if (imageData.size() > 11 && imageData.mid(8, 4) == QByteArrayLiteral("WEBP")) {
        return QStringLiteral("webp");
    }

    // Everything a media session has ever handed over here.
    return QStringLiteral("jpg");
}

}  // namespace

ArtworkFile::ArtworkFile(QString directory) : m_directory(std::move(directory)) {}

QString ArtworkFile::path() const {
    return m_path;
}

QString ArtworkFile::put(const QByteArray& imageData) {
    if (imageData.isEmpty()) {
        m_fingerprint.clear();
        m_path.clear();
        return m_path;
    }

    const QByteArray fingerprint = QCryptographicHash::hash(imageData, QCryptographicHash::Sha1);

    // The same picture again, which is what a media session hands over
    // every time its metadata is read.
    if (fingerprint == m_fingerprint && !m_path.isEmpty()) {
        return m_path;
    }

    if (m_directory.isEmpty() || !QDir().mkpath(m_directory)) {
        qCWarning(logArtwork) << "nowhere to put the album art:" << m_directory;
        return {};
    }

    const QString name = nameFor(m_turn) + QLatin1Char('.') + suffixFor(imageData);
    const QString where = QDir(m_directory).filePath(name);

    QFile file(where);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qCWarning(logArtwork) << "the album art could not be written:" << where;
        return {};
    }

    if (file.write(imageData) != imageData.size()) {
        qCWarning(logArtwork) << "the album art was only half written:" << where;
        file.close();
        return {};
    }

    file.close();

    m_fingerprint = fingerprint;
    m_path = where;
    m_turn = (m_turn + 1) % 2;

    return m_path;
}

}  // namespace lw::app
