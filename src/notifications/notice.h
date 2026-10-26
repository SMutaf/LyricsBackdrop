#pragma once

#include "core/enums.h"
#include "core/track_info.h"

#include <QMetaType>
#include <QObject>
#include <QString>

namespace lw::notifications {
Q_NAMESPACE

// Where a status may be shown. The service decides which channels a status
// belongs on; a sink serves one channel and shows whatever reaches it.
//
// A new way of showing something joins an existing channel and nothing else
// has to change. Only a genuinely new kind of surface needs a new channel.
enum class NoticeChannel {
    // The tray icon's tooltip: the current track and the latest status.
    Tray,

    // Something that interrupts the user, such as a desktop notification.
    // The rules for reaching this channel are deliberately the strictest.
    Alert,

    // Text in the lyrics area on the wallpaper itself.
    Wallpaper,
};
Q_ENUM_NS(NoticeChannel)

enum class NoticeStyle {
    // Shown briefly and then faded out.
    Transient,

    // A small tag that stays for as long as the track does, because it
    // describes the lyrics on screen rather than reporting an event.
    Persistent,
};
Q_ENUM_NS(NoticeStyle)

// A status event turned into something presentable, once, in one place, so
// that every sink shows the same wording.
struct Notice {
    core::StatusKind kind = core::StatusKind::LyricsNotFound;
    core::TrackInfo track;

    // A full sentence, for a tooltip or a notification body.
    QString text;

    // A couple of words for the tag on the wallpaper. Empty when this status
    // has nothing worth leaving on screen.
    QString tag;

    NoticeStyle style = NoticeStyle::Transient;

    // Whether a sink that can offer actions should offer these.
    bool offersManualSearch = false;
    bool offersMuteArtist = false;

    bool operator==(const Notice& other) const = default;
};

}  // namespace lw::notifications

Q_DECLARE_METATYPE(lw::notifications::Notice)
