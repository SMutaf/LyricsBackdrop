#include "state/state_message.h"

#include "core/lyrics_document_json.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QtEndian>

namespace lw::state {
namespace {

constexpr int kLengthPrefixBytes = 4;

const QString kTypeKey = QStringLiteral("type");
const QString kVersionKey = QStringLiteral("version");
const QString kDataKey = QStringLiteral("data");

const QHash<MessageType, QString>& typeNames() {
    static const QHash<MessageType, QString> names = {
        {MessageType::Snapshot, QStringLiteral("snapshot")},
        {MessageType::Track, QStringLiteral("track")},
        {MessageType::Lyrics, QStringLiteral("lyrics")},
        {MessageType::ActiveLine, QStringLiteral("activeLine")},
        {MessageType::Position, QStringLiteral("position")},
        {MessageType::Ahead, QStringLiteral("ahead")},
        {MessageType::Playback, QStringLiteral("playback")},
        {MessageType::Status, QStringLiteral("status")},
        {MessageType::Style, QStringLiteral("style")},
        {MessageType::Accent, QStringLiteral("accent")},
        {MessageType::Artwork, QStringLiteral("artwork")},
        {MessageType::Visibility, QStringLiteral("visibility")},
        {MessageType::DesktopVisibility, QStringLiteral("desktopVisibility")},
    };
    return names;
}

[[nodiscard]] QString nameForType(MessageType type) {
    return typeNames().value(type);
}

[[nodiscard]] MessageType typeForName(const QString& name) {
    for (auto entry = typeNames().constBegin(); entry != typeNames().constEnd(); ++entry) {
        if (entry.value() == name) {
            return entry.key();
        }
    }
    return MessageType::Unknown;
}

QJsonObject trackToJson(const core::TrackInfo& track) {
    QJsonObject object;
    object.insert(QStringLiteral("title"), track.title);
    object.insert(QStringLiteral("artist"), track.artist);
    object.insert(QStringLiteral("album"), track.album);
    object.insert(QStringLiteral("durationMs"), static_cast<double>(track.durationMs));
    object.insert(QStringLiteral("sourceApp"), track.sourceApp);
    return object;
}

core::TrackInfo trackFromJson(const QJsonObject& object) {
    core::TrackInfo track;
    track.title = object.value(QStringLiteral("title")).toString();
    track.artist = object.value(QStringLiteral("artist")).toString();
    track.album = object.value(QStringLiteral("album")).toString();
    track.durationMs = static_cast<qint64>(object.value(QStringLiteral("durationMs")).toDouble());
    track.sourceApp = object.value(QStringLiteral("sourceApp")).toString();
    return track;
}

QJsonArray tagsToJson(const QStringList& tags) {
    QJsonArray array;
    for (const QString& tag : tags) {
        array.append(tag);
    }
    return array;
}

QStringList tagsFromJson(const QJsonArray& array) {
    QStringList tags;
    tags.reserve(array.size());
    for (const QJsonValue& value : array) {
        if (value.isString()) {
            tags.append(value.toString());
        }
    }
    return tags;
}

// Playback state travels as a name rather than a number, so a reader built
// against a different revision cannot silently read Paused as Stopped.
const QHash<core::PlaybackState, QString>& playbackNames() {
    static const QHash<core::PlaybackState, QString> names = {
        {core::PlaybackState::Playing, QStringLiteral("playing")},
        {core::PlaybackState::Paused, QStringLiteral("paused")},
        {core::PlaybackState::Stopped, QStringLiteral("stopped")},
    };
    return names;
}

core::PlaybackState playbackFromName(const QString& name) {
    for (auto entry = playbackNames().constBegin(); entry != playbackNames().constEnd(); ++entry) {
        if (entry.value() == name) {
            return entry.key();
        }
    }
    return core::PlaybackState::Stopped;
}

}  // namespace

QByteArray encodeMessage(const Message& message) {
    QJsonObject envelope;
    envelope.insert(kTypeKey, nameForType(message.type));
    if (message.type == MessageType::Snapshot) {
        envelope.insert(kVersionKey, message.version);
    }
    envelope.insert(kDataKey, message.data);

    const QByteArray payload = QJsonDocument(envelope).toJson(QJsonDocument::Compact);

    QByteArray framed;
    framed.resize(kLengthPrefixBytes);
    qToBigEndian(static_cast<quint32>(payload.size()), reinterpret_cast<uchar*>(framed.data()));
    framed.append(payload);
    return framed;
}

QList<Message> decodeMessages(QByteArray& buffer, DecodeStatus& status) {
    status = DecodeStatus::Ok;

    QList<Message> messages;
    qsizetype consumed = 0;

    while (buffer.size() - consumed >= kLengthPrefixBytes) {
        const auto length = static_cast<qsizetype>(
            qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(buffer.constData() + consumed)));

        if (length <= 0 || length > kMaxMessageBytes) {
            // Nothing sensible can follow a length like that, and skipping
            // ahead would only be guessing where the next message starts.
            status = DecodeStatus::Corrupt;
            break;
        }

        if (buffer.size() - consumed - kLengthPrefixBytes < length) {
            break;  // the rest has not arrived yet
        }

        const QByteArray payload = buffer.mid(consumed + kLengthPrefixBytes, length);
        consumed += kLengthPrefixBytes + length;

        const QJsonDocument document = QJsonDocument::fromJson(payload);
        if (!document.isObject()) {
            status = DecodeStatus::Corrupt;
            break;
        }

        const QJsonObject envelope = document.object();

        Message message;
        message.type = typeForName(envelope.value(kTypeKey).toString());
        message.version = envelope.value(kVersionKey).toInt();
        message.data = envelope.value(kDataKey).toObject();

        // An unknown type is not corruption: a newer application may send a
        // message this reader has never heard of, and ignoring it is the whole
        // point of naming the types.
        if (message.type != MessageType::Unknown) {
            messages.append(message);
        }
    }

    buffer.remove(0, consumed);
    return messages;
}

QJsonObject stateToJson(const LyricsState& state) {
    QJsonObject object;
    object.insert(QStringLiteral("track"), trackToJson(state.track));
    object.insert(QStringLiteral("document"), core::documentToJson(state.document));
    object.insert(QStringLiteral("activeLineIndex"), state.activeLineIndex);
    object.insert(QStringLiteral("positionMs"), static_cast<double>(state.positionMs));
    object.insert(QStringLiteral("aheadMs"), static_cast<double>(state.aheadMs));
    object.insert(QStringLiteral("playbackState"), playbackNames().value(state.playbackState));
    object.insert(QStringLiteral("statusMessage"), state.statusMessage);
    object.insert(QStringLiteral("statusTags"), tagsToJson(state.statusTags));
    object.insert(QStringLiteral("style"), state.style);
    object.insert(QStringLiteral("accentColor"), state.accentColor);
    object.insert(QStringLiteral("artworkPath"), state.artworkPath);
    object.insert(QStringLiteral("lyricsVisible"), state.lyricsVisible);
    object.insert(QStringLiteral("desktopVisible"), state.desktopVisible);
    return object;
}

LyricsState stateFromJson(const QJsonObject& object) {
    LyricsState state;
    state.track = trackFromJson(object.value(QStringLiteral("track")).toObject());
    state.document = core::documentFromJson(object.value(QStringLiteral("document")).toObject());
    state.activeLineIndex = object.value(QStringLiteral("activeLineIndex")).toInt(-1);
    state.positionMs = static_cast<qint64>(object.value(QStringLiteral("positionMs")).toDouble());
    state.aheadMs = static_cast<qint64>(object.value(QStringLiteral("aheadMs")).toDouble());
    state.playbackState =
        playbackFromName(object.value(QStringLiteral("playbackState")).toString());
    state.statusMessage = object.value(QStringLiteral("statusMessage")).toString();
    state.statusTags = tagsFromJson(object.value(QStringLiteral("statusTags")).toArray());
    state.style = object.value(QStringLiteral("style")).toObject();
    state.accentColor = object.value(QStringLiteral("accentColor")).toString();
    state.artworkPath = object.value(QStringLiteral("artworkPath")).toString();
    state.lyricsVisible = object.value(QStringLiteral("lyricsVisible")).toBool(true);

    // Absent means visible, so a reader built before this field existed is
    // not left thinking the desktop is permanently covered.
    state.desktopVisible = object.value(QStringLiteral("desktopVisible")).toBool(true);
    return state;
}

Message snapshotMessage(const LyricsState& state) {
    Message message;
    message.type = MessageType::Snapshot;
    message.version = kProtocolVersion;
    message.data = stateToJson(state);
    return message;
}

Message messageForField(StateField field, const LyricsState& state) {
    Message message;

    switch (field) {
    case StateField::Track:
        message.type = MessageType::Track;
        message.data = trackToJson(state.track);
        break;
    case StateField::Lyrics:
        message.type = MessageType::Lyrics;
        message.data = core::documentToJson(state.document);
        break;
    case StateField::ActiveLine:
        message.type = MessageType::ActiveLine;
        message.data.insert(QStringLiteral("index"), state.activeLineIndex);
        break;
    case StateField::Position:
        message.type = MessageType::Position;
        message.data.insert(QStringLiteral("positionMs"), static_cast<double>(state.positionMs));
        break;
    case StateField::Ahead:
        message.type = MessageType::Ahead;
        message.data.insert(QStringLiteral("aheadMs"), static_cast<double>(state.aheadMs));
        break;
    case StateField::Playback:
        message.type = MessageType::Playback;
        message.data.insert(QStringLiteral("state"), playbackNames().value(state.playbackState));
        break;
    case StateField::Status:
        message.type = MessageType::Status;
        message.data.insert(QStringLiteral("message"), state.statusMessage);
        message.data.insert(QStringLiteral("tags"), tagsToJson(state.statusTags));
        break;
    case StateField::Style:
        message.type = MessageType::Style;
        message.data.insert(QStringLiteral("style"), state.style);
        break;
    case StateField::Accent:
        message.type = MessageType::Accent;
        message.data.insert(QStringLiteral("color"), state.accentColor);
        break;
    case StateField::Artwork:
        message.type = MessageType::Artwork;
        message.data.insert(QStringLiteral("path"), state.artworkPath);
        break;
    case StateField::Visibility:
        message.type = MessageType::Visibility;
        message.data.insert(QStringLiteral("visible"), state.lyricsVisible);
        break;
    case StateField::DesktopVisibility:
        message.type = MessageType::DesktopVisibility;
        message.data.insert(QStringLiteral("visible"), state.desktopVisible);
        break;
    }

    return message;
}

bool fieldForMessage(MessageType type, StateField& field) {
    switch (type) {
    case MessageType::Track:
        field = StateField::Track;
        return true;
    case MessageType::Lyrics:
        field = StateField::Lyrics;
        return true;
    case MessageType::ActiveLine:
        field = StateField::ActiveLine;
        return true;
    case MessageType::Position:
        field = StateField::Position;
        return true;
    case MessageType::Ahead:
        field = StateField::Ahead;
        return true;
    case MessageType::Playback:
        field = StateField::Playback;
        return true;
    case MessageType::Status:
        field = StateField::Status;
        return true;
    case MessageType::Style:
        field = StateField::Style;
        return true;
    case MessageType::Accent:
        field = StateField::Accent;
        return true;
    case MessageType::Artwork:
        field = StateField::Artwork;
        return true;
    case MessageType::Visibility:
        field = StateField::Visibility;
        return true;
    case MessageType::DesktopVisibility:
        field = StateField::DesktopVisibility;
        return true;
    case MessageType::Snapshot:
    case MessageType::Unknown:
        return false;
    }

    return false;
}

bool applyMessage(const Message& message, LyricsState& state) {
    switch (message.type) {
    case MessageType::Snapshot:
        state = stateFromJson(message.data);
        return true;
    case MessageType::Track:
        state.track = trackFromJson(message.data);
        return true;
    case MessageType::Lyrics:
        state.document = core::documentFromJson(message.data);
        return true;
    case MessageType::ActiveLine:
        state.activeLineIndex = message.data.value(QStringLiteral("index")).toInt(-1);
        return true;
    case MessageType::Position:
        state.positionMs =
            static_cast<qint64>(message.data.value(QStringLiteral("positionMs")).toDouble());
        return true;
    case MessageType::Ahead:
        state.aheadMs =
            static_cast<qint64>(message.data.value(QStringLiteral("aheadMs")).toDouble());
        return true;
    case MessageType::Playback:
        state.playbackState =
            playbackFromName(message.data.value(QStringLiteral("state")).toString());
        return true;
    case MessageType::Status:
        state.statusMessage = message.data.value(QStringLiteral("message")).toString();
        state.statusTags = tagsFromJson(message.data.value(QStringLiteral("tags")).toArray());
        return true;
    case MessageType::Style:
        state.style = message.data.value(QStringLiteral("style")).toObject();
        return true;
    case MessageType::Accent:
        state.accentColor = message.data.value(QStringLiteral("color")).toString();
        return true;
    case MessageType::Artwork:
        state.artworkPath = message.data.value(QStringLiteral("path")).toString();
        return true;
    case MessageType::Visibility:
        state.lyricsVisible = message.data.value(QStringLiteral("visible")).toBool(true);
        return true;
    case MessageType::DesktopVisibility:
        state.desktopVisible = message.data.value(QStringLiteral("visible")).toBool(true);
        return true;
    case MessageType::Unknown:
        return false;
    }

    return false;
}

}  // namespace lw::state
