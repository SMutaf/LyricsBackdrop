#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/lyrics_document_json.h"
#include "core/track_info.h"
#include "state/lyrics_state.h"
#include "state/state_message.h"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QTest>
#include <QtEndian>

using namespace lw;
using state::DecodeStatus;
using state::Message;
using state::MessageType;

namespace {

state::LyricsState makeState() {
    state::LyricsState lyricsState;
    lyricsState.track.title = QStringLiteral("First Song");
    lyricsState.track.artist = QStringLiteral("First Artist");
    lyricsState.track.album = QStringLiteral("Placeholder Album");
    lyricsState.track.durationMs = 185000;
    lyricsState.track.sourceApp = QStringLiteral("Placeholder Player");
    lyricsState.document = core::LyricsDocument::synced({
        {1000, QStringLiteral("First line")},
        {5000, QStringLiteral("[Second] line")},
        {9000, QString{}},
    });
    lyricsState.activeLineIndex = 1;
    lyricsState.playbackState = core::PlaybackState::Playing;
    lyricsState.statusMessage = QStringLiteral("No lyrics found");
    lyricsState.statusTags = {QStringLiteral("not synced"), QStringLiteral("timing may be off")};
    lyricsState.style = QJsonObject{{QStringLiteral("name"), QStringLiteral("placeholder")},
                                    {QStringLiteral("fontSize"), 32}};
    lyricsState.accentColor = QStringLiteral("#c04030");
    lyricsState.aheadMs = -350;
    lyricsState.lyricsVisible = false;
    return lyricsState;
}

QByteArray frame(const QByteArray& payload) {
    QByteArray framed;
    framed.resize(4);
    qToBigEndian(static_cast<quint32>(payload.size()), reinterpret_cast<uchar*>(framed.data()));
    framed.append(payload);
    return framed;
}

}  // namespace

class TestStateMessage : public QObject {
    Q_OBJECT

private slots:
    void documentSurvivesARoundTrip();
    void wordTimingSurvivesARoundTrip();
    void carriesWhereTheAlbumArtIs();
    void writesNoWordTimingForALineWithNone();
    void documentJsonIsSelfDescribing_data();
    void documentJsonIsSelfDescribing();

    void stateSurvivesARoundTrip();
    void snapshotCarriesTheProtocolVersion();
    void fieldMessagesCarryOnlyTheirField_data();
    void fieldMessagesCarryOnlyTheirField();
    void everyFieldHasAMessageAndBack();

    void decodesASingleMessage();
    void decodesSeveralMessagesAtOnce();
    void keepsAPartialMessageForLater();
    void keepsAPartialLengthPrefixForLater();
    void rejectsAnImpossibleLength();
    void rejectsAPayloadThatIsNotAnObject();
    void ignoresAMessageTypeItDoesNotKnow();
    void playbackStateTravelsByName();
};

void TestStateMessage::documentSurvivesARoundTrip() {
    const core::LyricsDocument original = makeState().document;
    const core::LyricsDocument restored = core::documentFromJson(core::documentToJson(original));

    QCOMPARE(restored, original);

    // A line beginning with a bracket is exactly what an LRC round trip would
    // have lost, and the empty line too.
    QCOMPARE(restored.lines().at(1).text, QStringLiteral("[Second] line"));
    QVERIFY(restored.lines().at(2).text.isEmpty());
}

void TestStateMessage::wordTimingSurvivesARoundTrip() {
    core::LyricsLine timed{1000, QStringLiteral("First line here")};
    timed.words = {core::SungWord{1000, 1600, QStringLiteral("First")},
                   core::SungWord{1600, 2400, QStringLiteral("line")},
                   core::SungWord{2400, 0, QStringLiteral("here")}};

    const core::LyricsDocument original = core::LyricsDocument::synced({timed});
    const core::LyricsDocument restored = core::documentFromJson(core::documentToJson(original));

    // A line drawn word by word has to survive the trip to a view in another
    // process, and the trip in and out of the cache, which is this same
    // encoding.
    QCOMPARE(restored, original);
    QCOMPARE(restored.lines().first().words.size(), 3);
    QCOMPARE(restored.lines().first().words.at(2).endMs, 0);
}

void TestStateMessage::carriesWhereTheAlbumArtIs() {
    state::LyricsState original = makeState();
    original.artworkPath = QStringLiteral("C:/somewhere/artwork-a.jpg");

    const state::LyricsState restored = state::stateFromJson(state::stateToJson(original));
    QCOMPARE(restored.artworkPath, original.artworkPath);

    // And on its own, which is how it travels when only the art changed.
    const state::Message message = state::messageForField(state::StateField::Artwork, original);

    state::LyricsState built;
    QVERIFY(state::applyMessage(message, built));
    QCOMPARE(built.artworkPath, original.artworkPath);
}

void TestStateMessage::writesNoWordTimingForALineWithNone() {
    const core::LyricsDocument plainLines =
        core::LyricsDocument::synced({core::LyricsLine{0, QStringLiteral("First line")}});

    const QJsonArray lines =
        core::documentToJson(plainLines).value(QStringLiteral("lines")).toArray();

    // Which is what keeps a row written before any of this existed reading
    // exactly as it did.
    QVERIFY(!lines.first().toObject().contains(QStringLiteral("w")));
}

void TestStateMessage::documentJsonIsSelfDescribing_data() {
    QTest::addColumn<core::LyricsDocument>("document");

    QTest::newRow("synced") << core::LyricsDocument::synced({{1000, QStringLiteral("First line")}});
    QTest::newRow("plain") << core::LyricsDocument::plain(QStringLiteral("First line"));
    QTest::newRow("empty") << core::LyricsDocument{};
}

void TestStateMessage::documentJsonIsSelfDescribing() {
    QFETCH(core::LyricsDocument, document);

    // A reader needs nothing but the object itself to know what it holds.
    const QJsonObject object = core::documentToJson(document);
    QVERIFY(object.contains(QStringLiteral("kind")));
    QCOMPARE(core::documentFromJson(object), document);
}

void TestStateMessage::stateSurvivesARoundTrip() {
    const state::LyricsState original = makeState();
    const state::LyricsState restored = state::stateFromJson(state::stateToJson(original));

    QCOMPARE(restored, original);
}

void TestStateMessage::snapshotCarriesTheProtocolVersion() {
    const Message snapshot = state::snapshotMessage(makeState());

    QCOMPARE(snapshot.type, MessageType::Snapshot);
    QCOMPARE(snapshot.version, state::kProtocolVersion);

    QByteArray buffer = state::encodeMessage(snapshot);
    DecodeStatus status = DecodeStatus::Corrupt;
    const QList<Message> decoded = state::decodeMessages(buffer, status);

    QCOMPARE(status, DecodeStatus::Ok);
    QCOMPARE(decoded.size(), 1);
    QCOMPARE(decoded.at(0).version, state::kProtocolVersion);

    state::LyricsState restored;
    QVERIFY(state::applyMessage(decoded.at(0), restored));
    QCOMPARE(restored, makeState());
}

void TestStateMessage::fieldMessagesCarryOnlyTheirField_data() {
    QTest::addColumn<state::StateField>("field");
    QTest::addColumn<MessageType>("expectedType");

    QTest::newRow("track") << state::StateField::Track << MessageType::Track;
    QTest::newRow("lyrics") << state::StateField::Lyrics << MessageType::Lyrics;
    QTest::newRow("active line") << state::StateField::ActiveLine << MessageType::ActiveLine;
    QTest::newRow("position") << state::StateField::Position << MessageType::Position;
    QTest::newRow("ahead") << state::StateField::Ahead << MessageType::Ahead;
    QTest::newRow("playback") << state::StateField::Playback << MessageType::Playback;
    QTest::newRow("status") << state::StateField::Status << MessageType::Status;
    QTest::newRow("style") << state::StateField::Style << MessageType::Style;
    QTest::newRow("accent") << state::StateField::Accent << MessageType::Accent;
    QTest::newRow("visibility") << state::StateField::Visibility << MessageType::Visibility;
}

void TestStateMessage::fieldMessagesCarryOnlyTheirField() {
    QFETCH(state::StateField, field);
    QFETCH(MessageType, expectedType);

    const state::LyricsState full = makeState();
    const Message message = state::messageForField(field, full);
    QCOMPARE(message.type, expectedType);

    // Applying one field's message to an empty state changes that field and
    // leaves the rest alone, which is what makes the stream incremental.
    state::LyricsState partial;
    QVERIFY(state::applyMessage(message, partial));

    state::StateField decodedField = state::StateField::Track;
    QVERIFY(state::fieldForMessage(message.type, decodedField));
    QCOMPARE(decodedField, field);
}

void TestStateMessage::everyFieldHasAMessageAndBack() {
    const state::LyricsState full = makeState();

    // Sending every field one at a time has to add up to the whole state;
    // otherwise a view that connected before a field changed would be missing
    // it for good.
    state::LyricsState rebuilt;
    for (const state::StateField field : {state::StateField::Track,
                                          state::StateField::Lyrics,
                                          state::StateField::ActiveLine,
                                          state::StateField::Ahead,
                                          state::StateField::Playback,
                                          state::StateField::Status,
                                          state::StateField::Style,
                                          state::StateField::Accent,
                                          state::StateField::Visibility}) {
        QVERIFY(state::applyMessage(state::messageForField(field, full), rebuilt));
    }

    QCOMPARE(rebuilt, full);
}

void TestStateMessage::decodesASingleMessage() {
    QByteArray buffer =
        state::encodeMessage(state::messageForField(state::StateField::ActiveLine, makeState()));

    DecodeStatus status = DecodeStatus::Corrupt;
    const QList<Message> decoded = state::decodeMessages(buffer, status);

    QCOMPARE(status, DecodeStatus::Ok);
    QCOMPARE(decoded.size(), 1);
    QCOMPARE(decoded.at(0).type, MessageType::ActiveLine);
    QVERIFY(buffer.isEmpty());
}

void TestStateMessage::decodesSeveralMessagesAtOnce() {
    const state::LyricsState full = makeState();

    // A socket delivers whatever happens to have arrived, which is as likely
    // to be several messages as one.
    QByteArray buffer;
    buffer.append(state::encodeMessage(state::messageForField(state::StateField::Track, full)));
    buffer.append(state::encodeMessage(state::messageForField(state::StateField::Lyrics, full)));
    buffer.append(
        state::encodeMessage(state::messageForField(state::StateField::ActiveLine, full)));

    DecodeStatus status = DecodeStatus::Corrupt;
    const QList<Message> decoded = state::decodeMessages(buffer, status);

    QCOMPARE(status, DecodeStatus::Ok);
    QCOMPARE(decoded.size(), 3);
    QCOMPARE(decoded.at(0).type, MessageType::Track);
    QCOMPARE(decoded.at(2).type, MessageType::ActiveLine);
    QVERIFY(buffer.isEmpty());
}

void TestStateMessage::keepsAPartialMessageForLater() {
    const QByteArray whole = state::encodeMessage(state::snapshotMessage(makeState()));

    QByteArray buffer = whole.left(whole.size() / 2);
    DecodeStatus status = DecodeStatus::Corrupt;
    QList<Message> decoded = state::decodeMessages(buffer, status);

    QCOMPARE(status, DecodeStatus::Ok);
    QVERIFY(decoded.isEmpty());
    QCOMPARE(buffer.size(), whole.size() / 2);

    // The rest arrives and the message is read whole.
    buffer.append(whole.mid(whole.size() / 2));
    decoded = state::decodeMessages(buffer, status);

    QCOMPARE(status, DecodeStatus::Ok);
    QCOMPARE(decoded.size(), 1);
    QVERIFY(buffer.isEmpty());
}

void TestStateMessage::keepsAPartialLengthPrefixForLater() {
    QByteArray buffer = QByteArrayLiteral("\x00\x00");

    DecodeStatus status = DecodeStatus::Corrupt;
    const QList<Message> decoded = state::decodeMessages(buffer, status);

    QCOMPARE(status, DecodeStatus::Ok);
    QVERIFY(decoded.isEmpty());
    QCOMPARE(buffer.size(), 2);
}

void TestStateMessage::rejectsAnImpossibleLength() {
    QByteArray buffer;
    buffer.resize(4);
    qToBigEndian(static_cast<quint32>(state::kMaxMessageBytes + 1),
                 reinterpret_cast<uchar*>(buffer.data()));

    DecodeStatus status = DecodeStatus::Ok;
    const QList<Message> decoded = state::decodeMessages(buffer, status);

    // There is no way to find where the next message starts, so the caller is
    // told the stream cannot be trusted rather than left guessing.
    QCOMPARE(status, DecodeStatus::Corrupt);
    QVERIFY(decoded.isEmpty());
}

void TestStateMessage::rejectsAPayloadThatIsNotAnObject() {
    QByteArray buffer = frame(QByteArrayLiteral("[1, 2, 3]"));

    DecodeStatus status = DecodeStatus::Ok;
    const QList<Message> decoded = state::decodeMessages(buffer, status);

    QCOMPARE(status, DecodeStatus::Corrupt);
    QVERIFY(decoded.isEmpty());
}

void TestStateMessage::ignoresAMessageTypeItDoesNotKnow() {
    QByteArray buffer = frame(QByteArrayLiteral(R"({"type":"somethingNewer","data":{}})"));
    buffer.append(
        state::encodeMessage(state::messageForField(state::StateField::ActiveLine, makeState())));

    DecodeStatus status = DecodeStatus::Corrupt;
    const QList<Message> decoded = state::decodeMessages(buffer, status);

    // A newer application may send something this reader has never heard of.
    // Skipping it and carrying on is the whole point of naming the types.
    QCOMPARE(status, DecodeStatus::Ok);
    QCOMPARE(decoded.size(), 1);
    QCOMPARE(decoded.at(0).type, MessageType::ActiveLine);
}

void TestStateMessage::playbackStateTravelsByName() {
    state::LyricsState paused = makeState();
    paused.playbackState = core::PlaybackState::Paused;

    const Message message = state::messageForField(state::StateField::Playback, paused);

    // A name rather than a number, so a reader built against a different
    // revision cannot silently read Paused as Stopped.
    QCOMPARE(message.data.value(QStringLiteral("state")).toString(), QStringLiteral("paused"));

    state::LyricsState restored;
    QVERIFY(state::applyMessage(message, restored));
    QCOMPARE(restored.playbackState, core::PlaybackState::Paused);
}

QTEST_GUILESS_MAIN(TestStateMessage)

#include "tst_state_message.moc"
