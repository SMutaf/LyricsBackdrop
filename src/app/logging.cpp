#include "app/logging.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QStandardPaths>
#include <QTextStream>

#include <memory>

namespace lw::app {
namespace {

// The handler runs on whichever thread logged, so everything it touches is
// guarded. Logging from two threads at once is ordinary, not exceptional.
QMutex& mutex() {
    static QMutex instance;
    return instance;
}

std::unique_ptr<QFile>& logFile() {
    static std::unique_ptr<QFile> file;
    return file;
}

QString& logPath() {
    static QString path;
    return path;
}

QtMessageHandler& previousHandler() {
    static QtMessageHandler handler = nullptr;
    return handler;
}

[[nodiscard]] QString levelName(QtMsgType type) {
    switch (type) {
    case QtDebugMsg:
        return QStringLiteral("debug");
    case QtInfoMsg:
        return QStringLiteral("info ");
    case QtWarningMsg:
        return QStringLiteral("warn ");
    case QtCriticalMsg:
        return QStringLiteral("error");
    case QtFatalMsg:
        return QStringLiteral("fatal");
    }
    return QStringLiteral("?    ");
}

void handleMessage(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    // The console keeps working, so running from a terminal is unchanged.
    if (previousHandler() != nullptr) {
        previousHandler()(type, context, message);
    }

    const QMutexLocker locker(&mutex());
    if (!logFile() || !logFile()->isOpen()) {
        return;
    }

    const QString line =
        QStringLiteral("%1  %2  %3  %4\n")
            .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs),
                 levelName(type),
                 QString::fromUtf8(context.category == nullptr ? "default" : context.category),
                 message);

    logFile()->write(line.toUtf8());
    logFile()->flush();

    if (logFile()->size() >= Logging::kMaxFileBytes) {
        // Rotating from inside the handler keeps the size bounded without
        // anything having to remember to check.
        logFile()->close();
        Logging::rotate(logPath());
        logFile()->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    }
}

}  // namespace

QString Logging::defaultPath() {
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty()) {
        return {};
    }

    return QDir(directory).filePath(QStringLiteral("lyrics-wallpaper.log"));
}

QString Logging::currentPath() {
    const QMutexLocker locker(&mutex());
    return logPath();
}

void Logging::rotate(const QString& path) {
    if (path.isEmpty()) {
        return;
    }

    // The oldest goes first, then each is moved up a number, so nothing is
    // ever overwritten by a file that is newer than it.
    const QString oldest = QStringLiteral("%1.%2").arg(path).arg(kKeptFiles);
    QFile::remove(oldest);

    for (int index = kKeptFiles - 1; index >= 1; --index) {
        const QString from = QStringLiteral("%1.%2").arg(path).arg(index);
        const QString to = QStringLiteral("%1.%2").arg(path).arg(index + 1);
        if (QFileInfo::exists(from)) {
            QFile::remove(to);
            QFile::rename(from, to);
        }
    }

    if (QFileInfo::exists(path)) {
        const QString first = QStringLiteral("%1.1").arg(path);
        QFile::remove(first);
        QFile::rename(path, first);
    }
}

bool Logging::start(const QString& path) {
    if (path.isEmpty()) {
        return false;
    }

    const QMutexLocker locker(&mutex());

    const QDir directory = QFileInfo(path).absoluteDir();
    if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
        return false;
    }

    if (QFileInfo(path).size() >= kMaxFileBytes) {
        rotate(path);
    }

    auto file = std::make_unique<QFile>(path);
    if (!file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return false;
    }

    logFile() = std::move(file);
    logPath() = path;

    if (previousHandler() == nullptr) {
        previousHandler() = qInstallMessageHandler(&handleMessage);
    }

    return true;
}

void Logging::stop() {
    const QMutexLocker locker(&mutex());

    if (previousHandler() != nullptr) {
        qInstallMessageHandler(previousHandler());
        previousHandler() = nullptr;
    }

    logFile().reset();
    logPath().clear();
}

}  // namespace lw::app
