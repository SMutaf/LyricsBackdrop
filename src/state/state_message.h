#pragma once

#include "state/lyrics_state.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace lw::state {

// The wire format between the application and a view that lives in another
// process.
//
// Framing is a four byte big endian length followed by a JSON object. The
// length prefix is what lets a reader know it has a whole message: a socket
// delivers whatever happens to have arrived, which is as likely to be half a
// message as two of them.
//
// JSON rather than something compact: these messages are small and rare, one
// per lyric line at the very most, and being able to read the stream while
// debugging a wallpaper plugin inside the desktop shell is worth far more than
// the bytes.

// Raised whenever the meaning of a message changes. A reader that does not
// recognise the version refuses the stream instead of guessing, because a
// plugin and an application are updated separately and will not always match.
inline constexpr int kProtocolVersion = 2;

// A single message may not exceed this. A length that claims more is a
// garbled or hostile stream, not a very long song.
inline constexpr int kMaxMessageBytes = 4 * 1024 * 1024;

enum class MessageType {
    Unknown,

    // The whole state, which is what a reader receives on connecting. It is
    // also the only message that carries the protocol version, since a reader
    // has to agree about the version before it can trust anything else.
    Snapshot,

    Track,
    Lyrics,
    ActiveLine,
    Position,
    Ahead,
    Playback,
    Status,
    Style,
    Accent,
    Artwork,
    Visibility,
    DesktopVisibility,
};

struct Message {
    MessageType type = MessageType::Unknown;

    // Only meaningful on a snapshot; zero elsewhere.
    int version = 0;

    QJsonObject data;
};

[[nodiscard]] QByteArray encodeMessage(const Message& message);

// What went wrong while reading, for a caller that has to decide whether to
// carry on or drop the connection.
enum class DecodeStatus {
    // Everything readable has been taken; the buffer holds a partial message
    // at most.
    Ok,

    // The stream cannot be trusted and the connection should be dropped: a
    // length outside any sane range, or a payload that is not an object.
    Corrupt,
};

// Takes every complete message out of `buffer`, leaving a partial tail
// behind for the next read.
[[nodiscard]] QList<Message> decodeMessages(QByteArray& buffer, DecodeStatus& status);

// The message that carries one part of the state.
[[nodiscard]] Message messageForField(StateField field, const LyricsState& state);

// The whole state, with the protocol version.
[[nodiscard]] Message snapshotMessage(const LyricsState& state);

// Applies a message to a state. Returns false for a message that could not be
// understood, in which case the state is untouched.
[[nodiscard]] bool applyMessage(const Message& message, LyricsState& state);

// Which part of the state a message changes, for turning a message back into
// the signal a view expects.
[[nodiscard]] bool fieldForMessage(MessageType type, StateField& field);

[[nodiscard]] QJsonObject stateToJson(const LyricsState& state);
[[nodiscard]] LyricsState stateFromJson(const QJsonObject& object);

}  // namespace lw::state
