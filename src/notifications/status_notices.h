#pragma once

#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"
#include "notifications/notice.h"

#include <optional>

namespace lw::notifications {

// How long a transient notice stays on the wallpaper before fading.
inline constexpr int kTransientVisibleMs = 4000;

// The status a lookup result deserves, or nothing when it deserves none.
//
// Deciding this from the result in one place keeps the four statuses in the
// brief from being derived differently by whoever happens to look at a
// result. A failed lookup is not covered here: a provider reports that
// itself, because only it knows the request failed rather than came back
// empty.
[[nodiscard]] std::optional<core::StatusEvent> statusForResult(const core::TrackInfo& track,
                                                               const core::LyricsResult& result);

// Turns a status event into presentable text. Every sink shows the same
// wording because every sink is handed the same notice.
[[nodiscard]] Notice makeNotice(const core::StatusEvent& event);

}  // namespace lw::notifications
