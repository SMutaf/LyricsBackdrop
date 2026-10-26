#include "notifications/status_notices.h"

#include "core/enums.h"
#include "core/lyrics_document.h"

#include <QString>

namespace lw::notifications {

std::optional<core::StatusEvent> statusForResult(const core::TrackInfo& track,
                                                 const core::LyricsResult& result) {
    core::StatusEvent status;
    status.track = track;

    if (!result.found()) {
        status.kind = core::StatusKind::LyricsNotFound;
        return status;
    }

    // A version whose length disagrees with the track is the more useful thing
    // to say: it explains lyrics that drift, which is what a user notices
    // first.
    if (result.durationMismatch) {
        status.kind = core::StatusKind::DurationMismatch;
        return status;
    }

    if (result.kind() == core::LyricsKind::Plain) {
        status.kind = core::StatusKind::PlainLyricsOnly;
        return status;
    }

    // Synced lyrics that fit the track need no explanation.
    return std::nullopt;
}

Notice makeNotice(const core::StatusEvent& event) {
    Notice notice;
    notice.kind = event.kind;
    notice.track = event.track;

    switch (event.kind) {
    case core::StatusKind::LyricsNotFound:
        notice.text = QStringLiteral("No lyrics found");
        notice.style = NoticeStyle::Transient;

        // The only status a user can usefully act on: searching by hand may
        // find a version the automatic match missed.
        notice.offersManualSearch = true;
        notice.offersMuteArtist = true;
        break;

    case core::StatusKind::PlainLyricsOnly:
        notice.text = QStringLiteral("Only unsynced lyrics found");

        // It describes the lyrics on screen rather than reporting an event, so
        // it stays for as long as they do.
        notice.tag = QStringLiteral("not synced");
        notice.style = NoticeStyle::Persistent;
        break;

    case core::StatusKind::DurationMismatch:
        notice.text = QStringLiteral("Closest matching version used, so the timing may be off");
        notice.tag = QStringLiteral("timing may be off");
        notice.style = NoticeStyle::Persistent;
        break;

    case core::StatusKind::NetworkUnavailable:
        notice.text =
            QStringLiteral("The lyrics service is not responding; cached tracks still work");
        notice.style = NoticeStyle::Transient;
        break;
    }

    return notice;
}

}  // namespace lw::notifications
