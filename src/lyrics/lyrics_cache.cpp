#include "lyrics/lyrics_cache.h"

#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/lyrics_document_json.h"
#include "core/lyrics_line.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

#include <limits>

namespace lw::lyrics {
namespace {

Q_LOGGING_CATEGORY(logCache, "lw.lyrics.cache")

// Documents are stored as JSON rather than as LRC text, through the shared
// encoding in core so that the cache and the state stream cannot drift apart.
[[nodiscard]] QString encodeDocument(const core::LyricsDocument& document) {
    if (document.kind() == core::LyricsKind::Plain) {
        return document.plainText();
    }

    const QJsonArray array = core::linesToJson(document.lines());
    return QString::fromUtf8(QJsonDocument(array).toJson(QJsonDocument::Compact));
}

[[nodiscard]] core::LyricsDocument decodeDocument(core::LyricsKind kind, const QString& content) {
    if (kind == core::LyricsKind::Plain) {
        return core::LyricsDocument::plain(content);
    }
    if (kind != core::LyricsKind::Synced) {
        return {};
    }

    const QJsonDocument json = QJsonDocument::fromJson(content.toUtf8());
    if (!json.isArray()) {
        return {};
    }

    return core::LyricsDocument::synced(core::linesFromJson(json.array()));
}

// Keys are folded so that the same song reported with different casing or
// spacing is one entry.
[[nodiscard]] QString foldKey(const QString& text) {
    return text.simplified().toCaseFolded();
}

}  // namespace

LyricsCache::LyricsCache(QObject* parent)
    : QObject(parent), m_connectionName(QStringLiteral("lw-lyrics-cache-") +
                                        QUuid::createUuid().toString(QUuid::WithoutBraces)) {}

LyricsCache::~LyricsCache() {
    close();
}

bool LyricsCache::open(const QString& path) {
    close();

    if (path != QStringLiteral(":memory:")) {
        const QDir directory = QFileInfo(path).absoluteDir();
        if (!directory.exists() && !directory.mkpath(QStringLiteral("."))) {
            qCWarning(logCache) << "could not create" << directory.absolutePath();
            return false;
        }
    }

    QSqlDatabase database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    database.setDatabaseName(path);
    if (!database.open()) {
        qCWarning(logCache) << "could not open" << path << database.lastError().text();
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }

    m_open = true;
    if (!createSchema()) {
        close();
        return false;
    }

    return true;
}

void LyricsCache::close() {
    if (!m_open) {
        return;
    }

    m_open = false;
    // The connection has to be gone before it can be removed, and the scope
    // keeps the QSqlDatabase copy from outliving it.
    {
        QSqlDatabase database = QSqlDatabase::database(m_connectionName, false);
        if (database.isValid()) {
            database.close();
        }
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool LyricsCache::isOpen() const {
    return m_open;
}

bool LyricsCache::createSchema() {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));

    const bool created = query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS lyrics ("
                                                   "  artist TEXT NOT NULL,"
                                                   "  title TEXT NOT NULL,"
                                                   "  duration_ms INTEGER NOT NULL,"
                                                   "  kind INTEGER NOT NULL,"
                                                   "  content TEXT NOT NULL,"
                                                   "  provider TEXT NOT NULL,"
                                                   "  duration_mismatch INTEGER NOT NULL,"
                                                   "  is_override INTEGER NOT NULL,"
                                                   "  stored_at_ms INTEGER NOT NULL,"
                                                   "  PRIMARY KEY (artist, title, duration_ms))"));
    if (!created) {
        qCWarning(logCache) << "could not create the table:" << query.lastError().text();
        return false;
    }

    if (!query.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS lyrics_by_song"
                                   " ON lyrics (artist, title)"))) {
        qCWarning(logCache) << "could not create the index:" << query.lastError().text();
        return false;
    }

    if (!bringUpToDate()) {
        return false;
    }

    if (!query.exec(QStringLiteral("PRAGMA user_version = %1").arg(kSchemaVersion))) {
        qCWarning(logCache) << "could not record the schema version:" << query.lastError().text();
        return false;
    }

    return true;
}

bool LyricsCache::bringUpToDate() {
    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    if (!query.exec(QStringLiteral("PRAGMA user_version")) || !query.next()) {
        qCWarning(logCache) << "could not read the schema version:" << query.lastError().text();
        return false;
    }

    // Read out and let go of first: a statement still open on the database
    // would stand in the way of changing it.
    const int version = query.value(0).toInt();
    query.finish();

    if (version < 2) {
        if (!query.exec(QStringLiteral("DELETE FROM lyrics WHERE provider = 'netease'"))) {
            qCWarning(logCache) << "could not take out the NetEase entries:"
                                << query.lastError().text();
            return false;
        }
        if (query.numRowsAffected() > 0) {
            qCInfo(logCache) << "took out" << query.numRowsAffected() << "entries from NetEase";
        }
    }

    return true;
}

std::optional<LyricsCache::Entry> LyricsCache::lookup(const NormalizedTrack& track,
                                                      qint64 nowMs) const {
    if (!m_open || track.title.isEmpty()) {
        return std::nullopt;
    }

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(QStringLiteral("SELECT duration_ms, kind, content, provider,"
                                 " duration_mismatch, is_override, stored_at_ms"
                                 " FROM lyrics WHERE artist = ? AND title = ?"));
    query.addBindValue(foldKey(track.artist));
    query.addBindValue(foldKey(track.title));

    if (!query.exec()) {
        qCWarning(logCache) << "lookup failed:" << query.lastError().text();
        return std::nullopt;
    }

    std::optional<Entry> best;
    qint64 bestDistanceMs = std::numeric_limits<qint64>::max();

    while (query.next()) {
        const qint64 durationMs = query.value(0).toLongLong();
        const bool isOverride = query.value(5).toBool();
        const qint64 storedAtMs = query.value(6).toLongLong();
        const auto kind = static_cast<core::LyricsKind>(query.value(1).toInt());

        // A duration either side cannot vouch for is no reason to reject a
        // row; players often report nothing at all.
        const bool comparable = durationMs > 0 && track.durationMs > 0;
        const qint64 distanceMs = comparable ? qAbs(durationMs - track.durationMs) : 0;
        if (comparable && distanceMs > kDurationToleranceMs && !isOverride) {
            continue;
        }

        const bool isNotFoundRecord = kind == core::LyricsKind::None;
        if (isNotFoundRecord && !isOverride && nowMs - storedAtMs >= kNotFoundTtlMs) {
            // Expired: worth asking the service again.
            continue;
        }

        Entry entry;
        entry.isOverride = isOverride;
        entry.storedAtMs = storedAtMs;
        entry.worthRechecking =
            !isOverride && kind == core::LyricsKind::Plain && nowMs - storedAtMs >= kPlainRecheckMs;
        entry.result.providerId = query.value(3).toString();
        entry.result.durationMismatch = query.value(4).toBool();
        entry.result.document = decodeDocument(kind, query.value(2).toString());

        // What the user chose by hand beats anything found automatically.
        if (isOverride) {
            return entry;
        }

        if (!best.has_value() || distanceMs < bestDistanceMs) {
            best = entry;
            bestDistanceMs = distanceMs;
        }
    }

    return best;
}

void LyricsCache::store(const NormalizedTrack& track,
                        const core::LyricsResult& result,
                        qint64 nowMs) {
    write(track, result, nowMs, false);
}

void LyricsCache::storeOverride(const NormalizedTrack& track,
                                const core::LyricsResult& result,
                                qint64 nowMs) {
    write(track, result, nowMs, true);
}

void LyricsCache::write(const NormalizedTrack& track,
                        const core::LyricsResult& result,
                        qint64 nowMs,
                        bool isOverride) {
    if (!m_open || track.title.isEmpty()) {
        return;
    }

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    query.prepare(QStringLiteral("INSERT OR REPLACE INTO lyrics"
                                 " (artist, title, duration_ms, kind, content, provider,"
                                 "  duration_mismatch, is_override, stored_at_ms)"
                                 " VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(foldKey(track.artist));
    query.addBindValue(foldKey(track.title));
    query.addBindValue(track.durationMs);
    query.addBindValue(static_cast<int>(result.document.kind()));
    query.addBindValue(encodeDocument(result.document));
    query.addBindValue(result.providerId);
    query.addBindValue(result.durationMismatch);
    query.addBindValue(isOverride);
    query.addBindValue(nowMs);

    if (!query.exec()) {
        qCWarning(logCache) << "could not store an entry:" << query.lastError().text();
    }
}

void LyricsCache::clear() {
    if (!m_open) {
        return;
    }

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    if (!query.exec(QStringLiteral("DELETE FROM lyrics"))) {
        qCWarning(logCache) << "could not clear the cache:" << query.lastError().text();
    }
}

int LyricsCache::entryCount() const {
    if (!m_open) {
        return 0;
    }

    QSqlQuery query(QSqlDatabase::database(m_connectionName));
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM lyrics")) || !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}

}  // namespace lw::lyrics
