#include "classifier/musicbrainz_response.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

namespace lw::classifier {
namespace {

[[nodiscard]] QString firstArtistName(const QJsonObject& recording) {
    const QJsonArray credits = recording.value(QStringLiteral("artist-credit")).toArray();
    for (const QJsonValue& credit : credits) {
        const QJsonObject artist = credit.toObject().value(QStringLiteral("artist")).toObject();
        const QString name = artist.value(QStringLiteral("name")).toString();
        if (!name.isEmpty()) {
            return name;
        }
    }
    return {};
}

}  // namespace

QList<MusicBrainzRecording> parseMusicBrainzRecordings(const QByteArray& json) {
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isObject()) {
        return {};
    }

    const QJsonArray array = document.object().value(QStringLiteral("recordings")).toArray();

    QList<MusicBrainzRecording> recordings;
    recordings.reserve(array.size());
    for (const QJsonValue& value : array) {
        const QJsonObject object = value.toObject();

        MusicBrainzRecording recording;
        recording.title = object.value(QStringLiteral("title")).toString();
        recording.artist = firstArtistName(object);
        recording.score = object.value(QStringLiteral("score")).toInt();

        if (!recording.title.isEmpty()) {
            recordings.append(recording);
        }
    }

    return recordings;
}

bool hasConfidentMatch(const QList<MusicBrainzRecording>& recordings) {
    for (const MusicBrainzRecording& recording : recordings) {
        if (recording.score >= kConfidentScore) {
            return true;
        }
    }
    return false;
}

}  // namespace lw::classifier
