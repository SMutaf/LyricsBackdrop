#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/i_lyrics_state_source.h"
#include "state/in_process_state_source.h"
#include "state/local_socket_state_server.h"
#include "state/local_socket_state_source.h"
#include "state/lyrics_state.h"
#include "state/lyrics_state_publisher.h"

#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTest>
#include <QUuid>

#include <memory>

using namespace lw;

namespace {

core::TrackInfo makeTrack(const QString& title = QStringLiteral("First Song")) {
    core::TrackInfo track;
    track.title = title;
    track.artist = QStringLiteral("First Artist");
    track.durationMs = 185000;
    return track;
}

core::LyricsDocument makeDocument() {
    return core::LyricsDocument::synced({
        {1000, QStringLiteral("First line")},
        {5000, QStringLiteral("Second line")},
    });
}

// A fresh name per test, so tests cannot collide with each other or with a
// socket a previous run left behind.
QString uniqueSocketName() {
    return QStringLiteral("lw-test-") + QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);
}

// Everything a view is told, recorded in order. The same recorder is used for
// both transports, because the view's side of the two has to be
// indistinguishable.
class SourceRecorder {
public:
    explicit SourceRecorder(state::ILyricsStateSource& source) {
        QObject::connect(&source,
                         &state::ILyricsStateSource::trackChanged,
                         &source,
                         [this](const core::TrackInfo& track) {
                             tracks.append(track);
                             order.append(QStringLiteral("track"));
                         });
        QObject::connect(&source,
                         &state::ILyricsStateSource::lyricsChanged,
                         &source,
                         [this](const core::LyricsDocument& document) {
                             documents.append(document);
                             order.append(QStringLiteral("lyrics"));
                         });
        QObject::connect(
            &source, &state::ILyricsStateSource::activeLineChanged, &source, [this](int index) {
                lines.append(index);
                order.append(QStringLiteral("activeLine"));
            });
        QObject::connect(&source,
                         &state::ILyricsStateSource::playbackStateChanged,
                         &source,
                         [this](core::PlaybackState playbackState) {
                             playbackStates.append(playbackState);
                             order.append(QStringLiteral("playback"));
                         });
        QObject::connect(&source,
                         &state::ILyricsStateSource::statusChanged,
                         &source,
                         [this](const QString& message, const QStringList& tags) {
                             statusMessages.append(message);
                             statusTags.append(tags);
                             order.append(QStringLiteral("status"));
                         });
        QObject::connect(&source,
                         &state::ILyricsStateSource::styleChanged,
                         &source,
                         [this](const QJsonObject& style) {
                             styles.append(style);
                             order.append(QStringLiteral("style"));
                         });
        QObject::connect(&source,
                         &state::ILyricsStateSource::lyricsVisibilityChanged,
                         &source,
                         [this](bool visible) {
                             visibilities.append(visible);
                             order.append(QStringLiteral("visibility"));
                         });
        QObject::connect(&source,
                         &state::ILyricsStateSource::stateReplaced,
                         &source,
                         [this](const state::LyricsState& replaced) {
                             snapshots.append(replaced);
                             order.append(QStringLiteral("snapshot"));
                         });
    }

    QList<core::TrackInfo> tracks;
    QList<core::LyricsDocument> documents;
    QList<int> lines;
    QList<core::PlaybackState> playbackStates;
    QStringList statusMessages;
    QList<QStringList> statusTags;
    QList<QJsonObject> styles;
    QList<bool> visibilities;
    QList<state::LyricsState> snapshots;
    QStringList order;
};

}  // namespace

class TestStateTransports : public QObject {
    Q_OBJECT

private slots:
    void init();

    void publisherStartsEmpty();
    void publisherReportsEachChangeOnce();
    void publisherIgnoresAValueThatIsAlreadyCurrent();
    void beginTrackClearsThePreviousSongFirst();

    void inProcessSourceIsAlwaysConnected();
    void inProcessSourceReportsEveryField();
    void inProcessSourceReadsTheStateDirectly();

    void socketSourceDeliversASnapshotOnConnecting();
    void socketSourceReceivesLaterChanges();
    void socketSourceCarriesTheWholeStateFaithfully();
    void socketSourceReportsLosingTheApplication();
    void socketServerCountsItsClients();
    void socketServerServesSeveralViews();
    void socketSourceIsNotConnectedWithoutAServer();
    void bothTransportsLookTheSameToAView();

private:
    std::unique_ptr<state::LyricsStatePublisher> m_publisher;
};

void TestStateTransports::init() {
    m_publisher = std::make_unique<state::LyricsStatePublisher>();
}

void TestStateTransports::publisherStartsEmpty() {
    const state::LyricsState empty;

    QCOMPARE(m_publisher->state(), empty);
    QCOMPARE(m_publisher->state().activeLineIndex, -1);
    QCOMPARE(m_publisher->state().playbackState, core::PlaybackState::Stopped);
    QVERIFY(m_publisher->state().lyricsVisible);
}

void TestStateTransports::publisherReportsEachChangeOnce() {
    QSignalSpy spy(m_publisher.get(), &state::LyricsStatePublisher::fieldChanged);
    QVERIFY(spy.isValid());

    m_publisher->setTrack(makeTrack());
    m_publisher->setLyrics(makeDocument());
    m_publisher->setActiveLineIndex(1);
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    m_publisher->setStatus(QStringLiteral("No lyrics found"), {QStringLiteral("not synced")});
    m_publisher->setStyle(QJsonObject{{QStringLiteral("name"), QStringLiteral("placeholder")}});
    m_publisher->setLyricsVisible(false);

    QCOMPARE(spy.count(), 7);
}

void TestStateTransports::publisherIgnoresAValueThatIsAlreadyCurrent() {
    m_publisher->setTrack(makeTrack());
    m_publisher->setActiveLineIndex(2);

    QSignalSpy spy(m_publisher.get(), &state::LyricsStatePublisher::fieldChanged);

    // A transport must never carry a message that says nothing, least of all
    // one that crosses a socket.
    m_publisher->setTrack(makeTrack());
    m_publisher->setActiveLineIndex(2);
    m_publisher->setPlaybackState(core::PlaybackState::Stopped);
    m_publisher->setLyricsVisible(true);

    QCOMPARE(spy.count(), 0);
}

void TestStateTransports::beginTrackClearsThePreviousSongFirst() {
    m_publisher->setTrack(makeTrack(QStringLiteral("First Song")));
    m_publisher->setLyrics(makeDocument());
    m_publisher->setActiveLineIndex(1);
    m_publisher->setStatus(QStringLiteral("Only unsynced lyrics found"),
                           {QStringLiteral("not synced")});

    state::InProcessStateSource source(*m_publisher);
    SourceRecorder recorder(source);

    m_publisher->beginTrack(makeTrack(QStringLiteral("Second Song")));

    // The lines and the current line go before the new track arrives, so no
    // view ever draws one song's title above another song's words.
    const auto trackPosition = recorder.order.indexOf(QStringLiteral("track"));
    const auto lyricsPosition = recorder.order.indexOf(QStringLiteral("lyrics"));
    const auto linePosition = recorder.order.indexOf(QStringLiteral("activeLine"));

    QVERIFY(lyricsPosition >= 0);
    QVERIFY(linePosition >= 0);
    QVERIFY(trackPosition > lyricsPosition);
    QVERIFY(trackPosition > linePosition);

    QVERIFY(m_publisher->state().document.isEmpty());
    QCOMPARE(m_publisher->state().activeLineIndex, -1);
    QVERIFY(m_publisher->state().statusTags.isEmpty());
}

void TestStateTransports::inProcessSourceIsAlwaysConnected() {
    const state::InProcessStateSource source(*m_publisher);

    // The application cannot be unreachable from inside itself.
    QVERIFY(source.isConnected());
}

void TestStateTransports::inProcessSourceReportsEveryField() {
    state::InProcessStateSource source(*m_publisher);
    SourceRecorder recorder(source);

    m_publisher->setTrack(makeTrack());
    m_publisher->setLyrics(makeDocument());
    m_publisher->setActiveLineIndex(1);
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    m_publisher->setStatus(QStringLiteral("No lyrics found"), {QStringLiteral("not synced")});
    m_publisher->setStyle(QJsonObject{{QStringLiteral("fontSize"), 32}});
    m_publisher->setLyricsVisible(false);

    QCOMPARE(recorder.tracks.size(), 1);
    QCOMPARE(recorder.tracks.at(0).title, QStringLiteral("First Song"));
    QCOMPARE(recorder.documents.size(), 1);
    QCOMPARE(recorder.lines, QList<int>({1}));
    QCOMPARE(recorder.playbackStates.size(), 1);
    QCOMPARE(recorder.statusMessages, QStringList({QStringLiteral("No lyrics found")}));
    QCOMPARE(recorder.styles.size(), 1);
    QCOMPARE(recorder.visibilities, QList<bool>({false}));
}

void TestStateTransports::inProcessSourceReadsTheStateDirectly() {
    m_publisher->setTrack(makeTrack());
    m_publisher->setActiveLineIndex(3);

    const state::InProcessStateSource source(*m_publisher);

    // A view that is created mid-song is correct straight away.
    QCOMPARE(source.state().track.title, QStringLiteral("First Song"));
    QCOMPARE(source.state().activeLineIndex, 3);
}

void TestStateTransports::socketSourceDeliversASnapshotOnConnecting() {
    m_publisher->setTrack(makeTrack());
    m_publisher->setLyrics(makeDocument());
    m_publisher->setActiveLineIndex(1);
    m_publisher->setPlaybackState(core::PlaybackState::Playing);

    const QString socketName = uniqueSocketName();
    state::LocalSocketStateServer server(*m_publisher);
    QVERIFY(server.listen(socketName));

    state::LocalSocketStateSource source;
    SourceRecorder recorder(source);
    QSignalSpy connectedSpy(&source, &state::ILyricsStateSource::connectedChanged);

    source.start(socketName);

    // A view that starts late is up to date without the application having to
    // notice it arrived.
    QTRY_COMPARE(recorder.snapshots.size(), 1);
    QVERIFY(source.isConnected());
    QCOMPARE(connectedSpy.count(), 1);

    const state::LyricsState received = recorder.snapshots.at(0);
    QCOMPARE(received.track.title, QStringLiteral("First Song"));
    QCOMPARE(received.document, makeDocument());
    QCOMPARE(received.activeLineIndex, 1);
    QCOMPARE(received.playbackState, core::PlaybackState::Playing);
}

void TestStateTransports::socketSourceReceivesLaterChanges() {
    const QString socketName = uniqueSocketName();
    state::LocalSocketStateServer server(*m_publisher);
    QVERIFY(server.listen(socketName));

    state::LocalSocketStateSource source;
    SourceRecorder recorder(source);
    source.start(socketName);
    QTRY_COMPARE(recorder.snapshots.size(), 1);

    m_publisher->setTrack(makeTrack(QStringLiteral("Second Song")));
    m_publisher->setLyrics(makeDocument());
    m_publisher->setActiveLineIndex(0);
    m_publisher->setActiveLineIndex(1);

    QTRY_COMPARE(recorder.lines.size(), 2);
    QCOMPARE(recorder.lines, QList<int>({0, 1}));
    QCOMPARE(recorder.tracks.size(), 1);
    QCOMPARE(recorder.tracks.at(0).title, QStringLiteral("Second Song"));
    QCOMPARE(recorder.documents.size(), 1);
    QCOMPARE(source.state().activeLineIndex, 1);
}

void TestStateTransports::socketSourceCarriesTheWholeStateFaithfully() {
    const QString socketName = uniqueSocketName();
    state::LocalSocketStateServer server(*m_publisher);
    QVERIFY(server.listen(socketName));

    state::LocalSocketStateSource source;
    SourceRecorder recorder(source);
    source.start(socketName);
    QTRY_COMPARE(server.clientCount(), 1);

    m_publisher->setTrack(makeTrack());
    m_publisher->setLyrics(core::LyricsDocument::synced({
        {1000, QStringLiteral("First line")},
        {5000, QStringLiteral("[Second] line")},
        {9000, QString{}},
    }));
    m_publisher->setStatus(QStringLiteral("No lyrics found"),
                           {QStringLiteral("not synced"), QStringLiteral("timing may be off")});
    m_publisher->setStyle(QJsonObject{{QStringLiteral("name"), QStringLiteral("placeholder")},
                                      {QStringLiteral("fontSize"), 32}});
    m_publisher->setLyricsVisible(false);

    QTRY_COMPARE(source.state(), m_publisher->state());

    // Lines that an LRC round trip would have mangled survive the socket.
    QCOMPARE(source.state().document.lines().at(1).text, QStringLiteral("[Second] line"));
    QVERIFY(source.state().document.lines().at(2).text.isEmpty());
    QCOMPARE(source.state().statusTags.size(), 2);
    QCOMPARE(source.state().style.value(QStringLiteral("fontSize")).toInt(), 32);
}

void TestStateTransports::socketSourceReportsLosingTheApplication() {
    const QString socketName = uniqueSocketName();
    auto server = std::make_unique<state::LocalSocketStateServer>(*m_publisher);
    QVERIFY(server->listen(socketName));

    state::LocalSocketStateSource source;
    source.start(socketName);
    QTRY_VERIFY(source.isConnected());

    QSignalSpy connectedSpy(&source, &state::ILyricsStateSource::connectedChanged);
    server.reset();

    // The view is told, so it can fade out rather than freeze on a line that
    // stopped being true.
    QTRY_VERIFY(!source.isConnected());
    QCOMPARE(connectedSpy.count(), 1);
    QCOMPARE(connectedSpy.at(0).at(0).toBool(), false);
}

void TestStateTransports::socketServerCountsItsClients() {
    const QString socketName = uniqueSocketName();
    state::LocalSocketStateServer server(*m_publisher);
    QVERIFY(server.listen(socketName));
    QCOMPARE(server.clientCount(), 0);

    {
        state::LocalSocketStateSource source;
        source.start(socketName);
        QTRY_COMPARE(server.clientCount(), 1);
    }

    QTRY_COMPARE(server.clientCount(), 0);
}

void TestStateTransports::socketServerServesSeveralViews() {
    const QString socketName = uniqueSocketName();
    state::LocalSocketStateServer server(*m_publisher);
    QVERIFY(server.listen(socketName));

    state::LocalSocketStateSource first;
    state::LocalSocketStateSource second;
    SourceRecorder firstRecorder(first);
    SourceRecorder secondRecorder(second);

    first.start(socketName);
    second.start(socketName);
    QTRY_COMPARE(server.clientCount(), 2);

    m_publisher->setActiveLineIndex(4);

    // One per monitor is a real configuration, so every view gets everything.
    QTRY_COMPARE(firstRecorder.lines, QList<int>({4}));
    QTRY_COMPARE(secondRecorder.lines, QList<int>({4}));
}

void TestStateTransports::socketSourceIsNotConnectedWithoutAServer() {
    state::LocalSocketStateSource source;
    source.start(uniqueSocketName());

    // Nothing is listening, so the view knows its state is not live and keeps
    // trying in the background rather than reporting stale lyrics.
    QTest::qWait(150);
    QVERIFY(!source.isConnected());
    QCOMPARE(source.state(), state::LyricsState{});
}

void TestStateTransports::bothTransportsLookTheSameToAView() {
    const QString socketName = uniqueSocketName();
    state::LocalSocketStateServer server(*m_publisher);
    QVERIFY(server.listen(socketName));

    state::InProcessStateSource direct(*m_publisher);
    state::LocalSocketStateSource overSocket;
    SourceRecorder directRecorder(direct);
    SourceRecorder socketRecorder(overSocket);

    overSocket.start(socketName);

    // Waiting on the client's own view of the connection would not be enough:
    // it reports itself connected as soon as the system accepts the socket,
    // which can be before the server has taken the connection and has anyone
    // to send to.
    QTRY_COMPARE(server.clientCount(), 1);
    QTRY_VERIFY(overSocket.isConnected());

    m_publisher->setTrack(makeTrack());
    m_publisher->setLyrics(makeDocument());
    m_publisher->setActiveLineIndex(1);
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    m_publisher->setStatus(QStringLiteral("No lyrics found"), {QStringLiteral("not synced")});
    m_publisher->setLyricsVisible(false);

    QTRY_COMPARE(socketRecorder.visibilities.size(), 1);

    // The whole point of the two transports: a view cannot tell them apart.
    // The snapshot is the one difference, and it only ever arrives first.
    QStringList socketOrder = socketRecorder.order;
    QCOMPARE(socketOrder.takeFirst(), QStringLiteral("snapshot"));
    QCOMPARE(socketOrder, directRecorder.order);
    QCOMPARE(overSocket.state(), direct.state());
}

QTEST_GUILESS_MAIN(TestStateTransports)

#include "tst_state_transports.moc"
