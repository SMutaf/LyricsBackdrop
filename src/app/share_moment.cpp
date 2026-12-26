#include "app/share_moment.h"

#include "core/lyric_timing.h"
#include "core/lyrics_document.h"
#include "core/lyrics_line.h"

#include <QList>
#include <QStringList>

#include <algorithm>

namespace lw::app {
namespace {

// How long after it began a line is looked at, where nobody knows when its
// words are sung: all of them have come by then in every way of showing them.
constexpr qint64 kLookMs = 1600;

// The same for the last word of a line whose words do have times, and how long
// before the next line it is looked at at the latest.
constexpr qint64 kWordMs = 350;
constexpr qint64 kLeavingMs = 150;

// For a song that does not say how long it is.
constexpr qint64 kUsualSongMs = 200000;

[[nodiscard]] core::LyricsDocument spread(const QString& text, qint64 lengthMs) {
    QStringList texts;
    for (const QString& line : text.split(QLatin1Char('\n'))) {
        if (!line.trimmed().isEmpty()) {
            texts.append(line.trimmed());
        }
    }

    const qint64 over = lengthMs > 0 ? lengthMs : kUsualSongMs;
    QList<core::LyricsLine> lines;
    lines.reserve(texts.size());
    for (qsizetype i = 0; i < texts.size(); ++i) {
        lines.append({over * (2 * i + 1) / (2 * texts.size()), texts.at(i), {}});
    }
    return core::LyricsDocument::synced(lines);
}

// Where in a line all of its words are there, and none has begun to go.
[[nodiscard]] qint64 momentIn(const core::LyricsLine& line, qint64 nextMs) {
    const qint64 end = nextMs > line.timeMs ? nextMs : line.timeMs + 4 * kLookMs;
    const QList<core::SungWord> words =
        line.words.isEmpty() ? QList<core::SungWord>{} : core::sungWords(line, nextMs);
    if (words.isEmpty()) {
        return std::min(line.timeMs + kLookMs, line.timeMs + (end - line.timeMs) * 6 / 10);
    }

    const core::SungWord& last = words.last();
    const qint64 into = std::max(kWordMs, (last.endMs - last.startMs) * 6 / 10);
    return std::max(last.startMs, std::min(last.startMs + into, end - kLeavingMs));
}

}  // namespace

ShareMoment::ShareMoment(const state::LyricsState& live) : m_state(live) {
    m_state.playbackState = core::PlaybackState::Playing;
    m_state.lyricsVisible = true;
    m_state.desktopVisible = true;
    m_state.statusMessage.clear();
    m_state.statusTags.clear();
    m_state.aheadMs = 0;

    if (live.document.kind() == core::LyricsKind::Plain) {
        m_state.document = spread(live.document.plainText(), live.track.durationMs);

        // Nobody knows which line it is at: the one as far down the words as
        // the song is along.
        m_state.activeLineIndex = -1;
        for (const core::LyricsLine& line : m_state.document.lines()) {
            if (line.timeMs > live.positionMs) {
                break;
            }
            ++m_state.activeLineIndex;
        }
    }

    const QList<core::LyricsLine>& lines = m_state.document.lines();
    m_hasLines = std::any_of(lines.cbegin(), lines.cend(), [](const core::LyricsLine& line) {
        return !line.text.trimmed().isEmpty();
    });
    if (!m_hasLines) {
        m_state.document = core::LyricsDocument::synced({{0, QStringLiteral("♪"), {}}});
        m_state.activeLineIndex = 0;
        return;
    }

    // The line being sung, or in a pause the one before it; at the start the
    // first.
    int at = std::clamp(m_state.activeLineIndex, 0, static_cast<int>(lines.size()) - 1);
    if (lines.at(at).text.trimmed().isEmpty()) {
        const int before = nextFrom(at, -1);
        at = before >= 0 ? before : nextFrom(at, 1);
    }
    m_state.activeLineIndex = at;
    settle();
}

bool ShareMoment::hasSong() const {
    return !m_state.track.isEmpty();
}

bool ShareMoment::hasLines() const {
    return m_hasLines;
}

QString ShareMoment::text() const {
    return m_hasLines ? m_state.document.lines().at(m_state.activeLineIndex).text.trimmed() : QString{};
}

int ShareMoment::line() const {
    return m_state.activeLineIndex;
}

bool ShareMoment::step(int by) {
    const int next = nextFrom(m_state.activeLineIndex, by);
    if (next < 0) {
        return false;
    }
    m_state.activeLineIndex = next;
    settle();
    return true;
}

bool ShareMoment::canStep(int by) const {
    return nextFrom(m_state.activeLineIndex, by) >= 0;
}

const state::LyricsState& ShareMoment::state() const {
    return m_state;
}

qint64 ShareMoment::lineStartMs() const {
    const QList<core::LyricsLine>& lines = m_state.document.lines();
    return m_state.activeLineIndex >= 0 && m_state.activeLineIndex < lines.size()
               ? lines.at(m_state.activeLineIndex).timeMs
               : 0;
}

void ShareMoment::setCover(const QString& path, const QString& accent) {
    m_state.artworkPath = path;
    m_state.accentColor = accent;
}

int ShareMoment::nextFrom(int line, int by) const {
    if (!m_hasLines || by == 0) {
        return -1;
    }
    const QList<core::LyricsLine>& lines = m_state.document.lines();
    const int way = by > 0 ? 1 : -1;
    for (int at = line + way; at >= 0 && at < lines.size(); at += way) {
        if (!lines.at(at).text.trimmed().isEmpty()) {
            return at;
        }
    }
    return -1;
}

void ShareMoment::settle() {
    const QList<core::LyricsLine>& lines = m_state.document.lines();
    const int at = m_state.activeLineIndex;
    const qint64 next = at + 1 < lines.size() ? lines.at(at + 1).timeMs : 0;
    m_state.positionMs = momentIn(lines.at(at), next);
}

}  // namespace lw::app
