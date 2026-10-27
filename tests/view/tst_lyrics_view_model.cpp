#include "core/enums.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/style_document.h"
#include "style/style_model.h"
#include "view/lyrics_view_model.h"

#include <QColor>
#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTest>
#include <QUrl>

#include <memory>

using namespace lw;

namespace {

core::TrackInfo makeTrack(const QString& title = QStringLiteral("First Song")) {
    core::TrackInfo track;
    track.title = title;
    track.artist = QStringLiteral("First Artist");
    return track;
}

core::LyricsDocument syncedDocument() {
    return core::LyricsDocument::synced({
        {1000, QStringLiteral("First line")},
        {5000, QStringLiteral("Second line")},
        {9000, QString{}},
    });
}

}  // namespace

class TestLyricsViewModel : public QObject {
    Q_OBJECT

private slots:
    void init();

    void startsEmptyButUsable();
    void followsTheTrack();
    void flattensSyncedLyricsToText();
    void keepsEmptyLinesThatMarkAnInstrumental();
    void reportsPlainLyricsSeparately();
    void forgetsLyricsWhenTheTrackChanges();
    void followsTheActiveLine();
    void followsPlayback();
    void followsTheStatus();
    void followsVisibility();
    void appliesAStyleFromTheStream();
    void offersSomewhereForABeatToComeFrom();
    void passesOnTheColourBorrowedFromTheAlbumArt();
    void keepsTheWallpaperItself();
    void followsDesktopVisibility();
    void reportsEverythingAfterASnapshot();

private:
    std::unique_ptr<state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<state::InProcessStateSource> m_source;
    std::unique_ptr<view::LyricsViewModel> m_model;
};

void TestLyricsViewModel::init() {
    m_publisher = std::make_unique<state::LyricsStatePublisher>();
    m_source = std::make_unique<state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<view::LyricsViewModel>(*m_source);
}

void TestLyricsViewModel::startsEmptyButUsable() {
    QVERIFY(m_model->trackTitle().isEmpty());
    QVERIFY(m_model->lines().isEmpty());
    QVERIFY(!m_model->hasLyrics());
    QVERIFY(!m_model->hasSyncedLyrics());
    QCOMPARE(m_model->activeLineIndex(), -1);
    QVERIFY(!m_model->isPlaying());
    QVERIFY(m_model->lyricsVisible());
    QVERIFY(m_model->isDesktopVisible());

    // A view built before anything is playing has a style to draw with.
    QVERIFY(m_model->style() != nullptr);
    QCOMPARE(m_model->style()->lyrics().value(QStringLiteral("fontSizePx")).toInt(), 34);
}

void TestLyricsViewModel::followsTheTrack() {
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::trackChanged);
    QVERIFY(spy.isValid());

    m_publisher->setTrack(makeTrack());

    QCOMPARE(spy.count(), 1);
    QCOMPARE(m_model->trackTitle(), QStringLiteral("First Song"));
    QCOMPARE(m_model->trackArtist(), QStringLiteral("First Artist"));
}

void TestLyricsViewModel::flattensSyncedLyricsToText() {
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::linesChanged);

    m_publisher->setLyrics(syncedDocument());

    QCOMPARE(spy.count(), 1);
    QVERIFY(m_model->hasLyrics());
    QVERIFY(m_model->hasSyncedLyrics());
    QCOMPARE(m_model->lines().size(), 3);
    QCOMPARE(m_model->lines().at(0), QStringLiteral("First line"));

    // Timestamps stay behind: which line is current has already been decided,
    // and the view has no use for the numbers.
    QVERIFY(m_model->plainText().isEmpty());
}

void TestLyricsViewModel::keepsEmptyLinesThatMarkAnInstrumental() {
    m_publisher->setLyrics(syncedDocument());

    // The blank line is what empties the display between verses, so it has to
    // reach the view rather than being tidied away.
    QCOMPARE(m_model->lines().size(), 3);
    QVERIFY(m_model->lines().at(2).isEmpty());
}

void TestLyricsViewModel::reportsPlainLyricsSeparately() {
    m_publisher->setLyrics(core::LyricsDocument::plain(QStringLiteral("First line\nSecond line")));

    QVERIFY(m_model->hasLyrics());
    QVERIFY(!m_model->hasSyncedLyrics());
    QCOMPARE(m_model->plainText(), QStringLiteral("First line\nSecond line"));

    // Split into lines here rather than in the view, so that the view has
    // one kind of thing to draw and one box to fit it in. A single item the
    // height of a whole song is what used to run off the screen.
    QCOMPARE(m_model->lines(),
             QStringList({QStringLiteral("First line"), QStringLiteral("Second line")}));
}

void TestLyricsViewModel::forgetsLyricsWhenTheTrackChanges() {
    m_publisher->setTrack(makeTrack());
    m_publisher->setLyrics(syncedDocument());
    m_publisher->setActiveLineIndex(1);

    m_publisher->beginTrack(makeTrack(QStringLiteral("Second Song")));

    QVERIFY(!m_model->hasLyrics());
    QVERIFY(m_model->lines().isEmpty());
    QCOMPARE(m_model->activeLineIndex(), -1);
    QCOMPARE(m_model->trackTitle(), QStringLiteral("Second Song"));
}

void TestLyricsViewModel::followsTheActiveLine() {
    m_publisher->setLyrics(syncedDocument());

    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::activeLineChanged);

    m_publisher->setActiveLineIndex(0);
    m_publisher->setActiveLineIndex(1);

    QCOMPARE(spy.count(), 2);
    QCOMPARE(m_model->activeLineIndex(), 1);
}

void TestLyricsViewModel::followsPlayback() {
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::playbackChanged);

    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    QVERIFY(m_model->isPlaying());
    QVERIFY(!m_model->isPaused());

    m_publisher->setPlaybackState(core::PlaybackState::Paused);
    QVERIFY(!m_model->isPlaying());
    QVERIFY(m_model->isPaused());

    m_publisher->setPlaybackState(core::PlaybackState::Stopped);
    QVERIFY(!m_model->isPlaying());
    QVERIFY(!m_model->isPaused());

    QCOMPARE(spy.count(), 3);
}

void TestLyricsViewModel::followsTheStatus() {
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::statusChanged);

    m_publisher->setStatus(QStringLiteral("No lyrics found"), {QStringLiteral("not synced")});

    QCOMPARE(spy.count(), 1);
    QCOMPARE(m_model->statusMessage(), QStringLiteral("No lyrics found"));
    QCOMPARE(m_model->statusTags(), QStringList({QStringLiteral("not synced")}));
}

void TestLyricsViewModel::followsVisibility() {
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::lyricsVisibleChanged);

    m_publisher->setLyricsVisible(false);

    QCOMPARE(spy.count(), 1);
    QVERIFY(!m_model->lyricsVisible());
}

void TestLyricsViewModel::appliesAStyleFromTheStream() {
    QSignalSpy spy(m_model->style(), &lw::style::StyleModel::changed);
    QVERIFY(spy.isValid());

    lw::style::StyleDocument document = lw::style::StyleDocument::defaults();
    document.setName(QStringLiteral("Placeholder"));
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("fontSizePx"), 60));
    m_publisher->setStyle(document.toJson());

    // An edit in the style editor redraws what is already on screen, which is
    // the reason the document travels with the state at all.
    QCOMPARE(spy.count(), 1);
    QCOMPARE(m_model->style()->lyrics().value(QStringLiteral("fontSizePx")).toInt(), 60);
    QCOMPARE(m_model->style()->name(), QStringLiteral("Placeholder"));
}

void TestLyricsViewModel::offersSomewhereForABeatToComeFrom() {
    QVERIFY(m_model->rhythm() != nullptr);

    // Nothing produces a beat yet, and the view has to be able to tell that
    // apart from a quiet moment: an animation bound to it stands still rather
    // than waiting for something that is never coming.
    QVERIFY(!m_model->rhythm()->isActive());
    QCOMPARE(m_model->rhythm()->beatStrength(), 0.0);
    QCOMPARE(m_model->rhythm()->tempoBpm(), 0.0);
}

void TestLyricsViewModel::passesOnTheColourBorrowedFromTheAlbumArt() {
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::accentColorChanged);
    QVERIFY(spy.isValid());

    // Nothing to borrow until something is playing with a cover. Fully
    // transparent is how that is said: an invalid colour would report full
    // alpha and be drawn as black.
    QCOMPARE(m_model->accentColor().alpha(), 0);

    m_publisher->setAccentColor(QStringLiteral("#c04030"));

    QCOMPARE(spy.count(), 1);
    QCOMPARE(m_model->accentColor(), QColor(0xc0, 0x40, 0x30));

    m_publisher->setAccentColor(QString{});
    QCOMPARE(m_model->accentColor().alpha(), 0);

    m_publisher->setAccentColor(QStringLiteral("not a colour"));
    QCOMPARE(m_model->accentColor().alpha(), 0);
}

void TestLyricsViewModel::keepsTheWallpaperItself() {
    // The wallpaper does not come down the stream: it is what the wallpaper
    // host knows and the application does not.
    QSignalSpy wallpaperSpy(m_model.get(), &view::LyricsViewModel::wallpaperUrlChanged);

    m_model->setWallpaperUrl(QUrl(QStringLiteral("file:///placeholder.png")));
    QCOMPARE(wallpaperSpy.count(), 1);
    QCOMPARE(m_model->wallpaperUrl().toString(), QStringLiteral("file:///placeholder.png"));
}

void TestLyricsViewModel::followsDesktopVisibility() {
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::desktopVisibleChanged);
    QVERIFY(m_model->isDesktopVisible());

    // It travels with the state, because when the view runs inside the
    // desktop shell the application is the only thing that can know.
    m_publisher->setDesktopVisible(false);
    QCOMPARE(spy.count(), 1);
    QVERIFY(!m_model->isDesktopVisible());

    m_publisher->setDesktopVisible(false);
    QCOMPARE(spy.count(), 1);
}

void TestLyricsViewModel::reportsEverythingAfterASnapshot() {
    // A view that joins mid-song receives the whole state at once, and has to
    // report every part of it rather than only what changes afterwards.
    m_publisher->setTrack(makeTrack());
    m_publisher->setLyrics(syncedDocument());
    m_publisher->setActiveLineIndex(1);
    m_publisher->setPlaybackState(core::PlaybackState::Playing);

    state::InProcessStateSource lateSource(*m_publisher);
    const view::LyricsViewModel lateModel(lateSource);

    QCOMPARE(lateModel.trackTitle(), QStringLiteral("First Song"));
    QCOMPARE(lateModel.lines().size(), 3);
    QCOMPARE(lateModel.activeLineIndex(), 1);
    QVERIFY(lateModel.isPlaying());
}

QTEST_GUILESS_MAIN(TestLyricsViewModel)

#include "tst_lyrics_view_model.moc"
