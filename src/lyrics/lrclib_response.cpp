#include "lyrics/lrclib_response.h"

#include "core/lrc_parser.h"
#include "core/lyrics_document.h"
#include "lyrics/lyricsfile.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include <limits>

namespace lw::lyrics {
namespace {

LrclibCandidate candidateFromObject(const QJsonObject& object) {
    LrclibCandidate candidate;
    candidate.id = static_cast<qint64>(object.value(QStringLiteral("id")).toDouble());
    candidate.trackName = object.value(QStringLiteral("trackName")).toString();
    candidate.artistName = object.value(QStringLiteral("artistName")).toString();
    candidate.albumName = object.value(QStringLiteral("albumName")).toString();
    candidate.instrumental = object.value(QStringLiteral("instrumental")).toBool();
    candidate.plainLyrics = object.value(QStringLiteral("plainLyrics")).toString();
    candidate.syncedLyrics = object.value(QStringLiteral("syncedLyrics")).toString();
    candidate.lyricsfile = object.value(QStringLiteral("lyricsfile")).toString();
    candidate.hasWordSync = object.value(QStringLiteral("hasWordSync")).toBool();

    // LRCLIB reports seconds, sometimes fractional.
    const double durationSeconds = object.value(QStringLiteral("duration")).toDouble();
    candidate.durationMs = static_cast<qint64>(durationSeconds * 1000.0);

    return candidate;
}

[[nodiscard]] qint64 durationDistanceMs(const LrclibCandidate& candidate, qint64 durationMs) {
    if (durationMs <= 0 || candidate.durationMs <= 0) {
        // Nothing to compare, so nothing counts against the candidate.
        return 0;
    }
    return qAbs(candidate.durationMs - durationMs);
}

}  // namespace

LrclibCandidate parseLrclibCandidate(const QByteArray& json) {
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isObject()) {
        return {};
    }
    return candidateFromObject(document.object());
}

QList<LrclibCandidate> parseLrclibCandidates(const QByteArray& json) {
    const QJsonDocument document = QJsonDocument::fromJson(json);

    QList<LrclibCandidate> candidates;
    if (document.isArray()) {
        const QJsonArray array = document.array();
        candidates.reserve(array.size());
        for (const QJsonValue& value : array) {
            if (value.isObject()) {
                candidates.append(candidateFromObject(value.toObject()));
            }
        }
    } else if (document.isObject()) {
        // A single object is accepted too, so the same reader serves both
        // endpoints.
        candidates.append(candidateFromObject(document.object()));
    }

    return candidates;
}

int chooseLrclibCandidate(const QList<LrclibCandidate>& candidates, qint64 durationMs) {
    int best = -1;
    qint64 bestDistanceMs = std::numeric_limits<qint64>::max();
    bool bestIsSynced = false;
    bool bestHasWords = false;

    for (int index = 0; index < candidates.size(); ++index) {
        const LrclibCandidate& candidate = candidates.at(index);
        if (candidate.instrumental || !candidate.hasLyrics()) {
            // An instrumental is a real answer, but not one that can be shown.
            continue;
        }

        const qint64 distanceMs = durationDistanceMs(candidate, durationMs);
        const bool isSynced = !candidate.syncedLyrics.isEmpty();
        const bool hasWords = isSynced && candidate.hasWordSync;

        if (best < 0) {
            best = index;
            bestDistanceMs = distanceMs;
            bestIsSynced = isSynced;
            bestHasWords = hasWords;
            continue;
        }

        // A version that fits the track beats one that does not, whatever it
        // offers; among versions that fit equally well, synced lyrics win, and
        // of those the ones that say when each word is sung.
        const bool withinTolerance = distanceMs <= kDurationToleranceMs;
        const bool bestWithinTolerance = bestDistanceMs <= kDurationToleranceMs;

        bool better = false;
        if (withinTolerance != bestWithinTolerance) {
            better = withinTolerance;
        } else if (isSynced != bestIsSynced) {
            better = isSynced;
        } else if (hasWords != bestHasWords && withinTolerance) {
            better = hasWords;
        } else {
            better = distanceMs < bestDistanceMs;
        }

        if (better) {
            best = index;
            bestDistanceMs = distanceMs;
            bestIsSynced = isSynced;
            bestHasWords = hasWords;
        }
    }

    return best;
}

core::LyricsResult toLyricsResult(const LrclibCandidate& candidate, qint64 durationMs) {
    core::LyricsResult result;
    result.providerId = QString::fromUtf8(kLrclibProviderId);

    if (candidate.instrumental || !candidate.hasLyrics()) {
        return result;
    }

    if (candidate.hasWordSync) {
        result.document = core::LyricsDocument::synced(linesWithWords(candidate.lyricsfile));
    }

    if (result.document.isEmpty() && !candidate.syncedLyrics.isEmpty()) {
        result.document = core::parseLrc(candidate.syncedLyrics).document;
    }

    // Either there were no synced lyrics, or they turned out to be unusable.
    if (result.document.isEmpty() && !candidate.plainLyrics.isEmpty()) {
        result.document = core::LyricsDocument::plain(candidate.plainLyrics);
    }

    result.durationMismatch = durationDistanceMs(candidate, durationMs) > kDurationToleranceMs;
    return result;
}

}  // namespace lw::lyrics
