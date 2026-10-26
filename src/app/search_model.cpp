#include "app/search_model.h"

#include <QStringList>

namespace lw::app {
namespace {

// Enough of the words to recognise a version by, and few enough to sit in a
// list without turning it into a wall of text.
constexpr int kPreviewLines = 4;

[[nodiscard]] QString previewOf(const lyrics::LrclibCandidate& candidate) {
    // The plain text, because the timestamps in the synced form would be most
    // of what the user saw.
    QString text = candidate.plainLyrics;
    if (text.isEmpty()) {
        text = candidate.syncedLyrics;
    }

    QStringList lines;
    const QStringList all = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString& line : all) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }

        lines.append(trimmed);
        if (lines.size() >= kPreviewLines) {
            break;
        }
    }

    return lines.join(QLatin1Char('\n'));
}

}  // namespace

SearchModel::SearchModel(QObject* parent) : QAbstractListModel(parent) {}

int SearchModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_candidates.size());
}

QHash<int, QByteArray> SearchModel::roleNames() const {
    return {
        {TitleRole, QByteArrayLiteral("title")},
        {ArtistRole, QByteArrayLiteral("artist")},
        {AlbumRole, QByteArrayLiteral("album")},
        {DurationRole, QByteArrayLiteral("duration")},
        {DurationDeltaRole, QByteArrayLiteral("durationDelta")},
        {SyncedRole, QByteArrayLiteral("synced")},
        {PreviewRole, QByteArrayLiteral("preview")},
    };
}

QVariant SearchModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_candidates.size()) {
        return {};
    }

    const lyrics::LrclibCandidate& candidate = m_candidates.at(index.row());

    switch (role) {
    case TitleRole:
        return candidate.trackName;
    case ArtistRole:
        return candidate.artistName;
    case AlbumRole:
        return candidate.albumName;
    case DurationRole:
        return formatDuration(candidate.durationMs);
    case DurationDeltaRole: {
        if (m_referenceDurationMs <= 0 || candidate.durationMs <= 0) {
            return QString{};
        }

        // Said in words rather than left as arithmetic: the whole reason to
        // show a duration is to judge whether it is the same recording.
        const qint64 differenceMs = candidate.durationMs - m_referenceDurationMs;
        if (qAbs(differenceMs) <= lyrics::kDurationToleranceMs) {
            return QStringLiteral("matches this track");
        }

        return QStringLiteral("%1%2 s")
            .arg(differenceMs > 0 ? QStringLiteral("+") : QStringLiteral("-"))
            .arg(qAbs(differenceMs) / 1000);
    }
    case SyncedRole:
        return !candidate.syncedLyrics.isEmpty();
    case PreviewRole:
        return previewOf(candidate);
    default:
        break;
    }

    return {};
}

void SearchModel::setReferenceDurationMs(qint64 durationMs) {
    if (m_referenceDurationMs == durationMs) {
        return;
    }

    m_referenceDurationMs = durationMs;

    if (!m_candidates.isEmpty()) {
        // Only how far each version is from the track has changed.
        emit dataChanged(index(0), index(rowCount() - 1), {DurationDeltaRole});
    }
}

qint64 SearchModel::referenceDurationMs() const {
    return m_referenceDurationMs;
}

void SearchModel::setCandidates(const QList<lyrics::LrclibCandidate>& candidates) {
    beginResetModel();

    m_candidates.clear();
    m_candidates.reserve(candidates.size());
    for (const lyrics::LrclibCandidate& candidate : candidates) {
        // A version with nothing to show is not worth offering, and an
        // instrumental has nothing by definition.
        if (candidate.hasLyrics() && !candidate.instrumental) {
            m_candidates.append(candidate);
        }
    }

    endResetModel();
    emit countChanged();
}

void SearchModel::clear() {
    if (m_candidates.isEmpty()) {
        return;
    }

    beginResetModel();
    m_candidates.clear();
    endResetModel();
    emit countChanged();
}

core::LyricsResult SearchModel::resultAt(int row) const {
    if (row < 0 || row >= m_candidates.size()) {
        return core::LyricsResult::notFound();
    }

    core::LyricsResult result = lyrics::toLyricsResult(m_candidates.at(row), m_referenceDurationMs);

    // The user chose it, so it is right by definition and nothing should warn
    // them about a duration they already looked at.
    result.durationMismatch = false;
    result.providerId = QStringLiteral("manual");
    return result;
}

QString SearchModel::formatDuration(qint64 durationMs) {
    if (durationMs <= 0) {
        return QStringLiteral("unknown");
    }

    const qint64 totalSeconds = durationMs / 1000;
    return QStringLiteral("%1:%2")
        .arg(totalSeconds / 60)
        .arg(totalSeconds % 60, 2, 10, QLatin1Char('0'));
}

}  // namespace lw::app
