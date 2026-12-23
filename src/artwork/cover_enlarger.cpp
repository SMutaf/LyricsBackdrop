#include "artwork/cover_enlarger.h"

#include "artwork/enlarged_cover.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QImage>
#include <QImageReader>
#include <QLoggingCategory>
#include <QMetaObject>
#include <QThread>

#include <algorithm>

namespace lw::artwork {
namespace {

Q_LOGGING_CATEGORY(logCover, "lw.artwork")

// A few hundred kilobytes each.
constexpr qsizetype kKept = 12;

// Half the processors, and no more than four: the rest are for whatever else
// is going on.
[[nodiscard]] int threadsToUse() {
    return std::clamp(QThread::idealThreadCount() / 2, 1, 4);
}

[[nodiscard]] QByteArray nameOf(const QByteArray& cover) {
    return QCryptographicHash::hash(cover, QCryptographicHash::Sha1);
}

[[nodiscard]] QByteArray largeOf(const QByteArray& cover, const std::atomic<bool>& stop) {
    QBuffer bytes;
    bytes.setData(cover);
    if (!bytes.open(QIODevice::ReadOnly)) {
        return {};
    }

    // Its size stands at the head of the file, and is all that has to be read
    // of one that is large already.
    QImageReader reader(&bytes);
    reader.setAutoTransform(true);
    if (reader.size().isValid() && !isWorthEnlarging(reader.size())) {
        return {};
    }

    QElapsedTimer took;
    took.start();
    const QImage small = reader.read();
    const QImage large = enlargedCover(small, threadsToUse(), stop);
    if (large.isNull()) {
        return {};
    }

    QByteArray written;
    QBuffer out(&written);
    if (!out.open(QIODevice::WriteOnly) || !large.save(&out, "JPG", 93)) {
        qCWarning(logCover) << "the enlarged album art could not be written";
        return {};
    }
    qCInfo(logCover) << "album art enlarged from" << small.size() << "to" << large.size() << "in"
                     << took.elapsed() << "ms";
    return written;
}

}  // namespace

CoverEnlarger::CoverEnlarger(QObject* parent) : QObject(parent) {
    m_pool.setMaxThreadCount(1);
    m_pool.setThreadPriority(QThread::LowestPriority);
}

CoverEnlarger::~CoverEnlarger() {
    stop();
    m_pool.waitForDone();
}

QByteArray CoverEnlarger::made(const QByteArray& cover) const {
    if (cover.isEmpty()) {
        return {};
    }
    const QByteArray name = nameOf(cover);
    for (const Made& each : m_made) {
        if (each.name == name) {
            return each.large;
        }
    }
    return {};
}

void CoverEnlarger::enlarge(const QByteArray& cover) {
    if (cover == m_asked) {
        return;
    }
    stop();
    if (cover.isEmpty()) {
        return;
    }
    if (const QByteArray large = made(cover); !large.isEmpty()) {
        emit ready(cover, large);
        return;
    }

    m_asked = cover;
    m_stop = std::make_shared<std::atomic<bool>>(false);
    m_pool.start([this, cover, stop = m_stop] {
        const QByteArray large = largeOf(cover, *stop);
        QMetaObject::invokeMethod(
            this,
            [this, cover, large, stop] {
                if (!*stop) {
                    finished(cover, large);
                }
            },
            Qt::QueuedConnection);
    });
}

void CoverEnlarger::stop() {
    if (m_stop) {
        *m_stop = true;
        m_stop.reset();
    }
    m_asked.clear();
}

void CoverEnlarger::finished(const QByteArray& cover, const QByteArray& large) {
    // Still the one asked about, so that a cover there is nothing to be made
    // of is not tried again every time the player names it.
    if (large.isEmpty()) {
        return;
    }
    m_made.append({nameOf(cover), large});
    if (m_made.size() > kKept) {
        m_made.removeFirst();
    }
    emit ready(cover, large);
}

}  // namespace lw::artwork
