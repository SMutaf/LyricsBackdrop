#include "core/enums.h"
#include "core/fake_clock.h"
#include "core/lyrics_document.h"
#include "core/track_info.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/style_document.h"
#include "style/style_model.h"
#include "view/lyrics_view_model.h"

#include <QColor>
#include <QImage>
#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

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
    void timesTheWordsOfTheCurrentLine();
    void givesTheWordsOnlyOfLinesThatSayWhenTheyAreSung();
    void saysWhereTheWordsAreAheadOfTheSong();
    void hasNoWordsForLyricsWithNoTimestamps();
    void carriesThePositionForwardWhilePlaying();
    void leavesThePositionWhereItIsWhilePaused();
    void takesThePositionUpWhereAPauseLeftIt();
    void saysHowMuchOfTheSongHasBeenPlayed();
    void goesByTheWordsWhereNobodySaysTheLength();
    void fillsTheLineAsItIsSung();
    void followsPlayback();
    void followsTheStatus();
    void followsVisibility();
    void appliesAStyleFromTheStream();
    void offersSomewhereForABeatToComeFrom();
    void passesOnTheColourBorrowedFromTheAlbumArt();
    void keepsTheWallpaperItself();
    void saysHowLightTheDesktopIs();
    void followsDesktopVisibility();
    void reportsEverythingAfterASnapshot();

private:
    void playFirstLine();

    std::unique_ptr<state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<state::InProcessStateSource> m_source;
    std::unique_ptr<view::LyricsViewModel> m_model;
    std::unique_ptr<core::FakeClock> m_clock;
};

void TestLyricsViewModel::init() {
    m_publisher = std::make_unique<state::LyricsStatePublisher>();
    m_source = std::make_unique<state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<view::LyricsViewModel>(*m_source);

    // Time only moves when a test moves it, so "carried forward on its own
    // clock" is something that can be asserted rather than waited for.
    m_clock = std::make_unique<core::FakeClock>(10000);
    m_model->setClock(m_clock.get());
}

// A song playing, with the first line current.
void TestLyricsViewModel::playFirstLine() {
    m_publisher->beginTrack(makeTrack());
    m_publisher->setLyrics(syncedDocument());
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    m_publisher->setPositionMs(1000);
    m_publisher->setActiveLineIndex(0);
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
    QCOMPARE(m_model->style()->lyrics().value(QStringLiteral("fontSizePx")).toInt(), 48);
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

void TestLyricsViewModel::timesTheWordsOfTheCurrentLine() {
    playFirstLine();

    const QVariantList words = m_model->activeWords();
    QCOMPARE(words.size(), 2);
    QCOMPARE(words.first().toMap().value(QStringLiteral("text")).toString(),
             QStringLiteral("First"));

    // In the same milliseconds as the position, and inside the room the
    // line has before the next one.
    QCOMPARE(m_model->activeLineStartMs(), 1000);
    QCOMPARE(words.first().toMap().value(QStringLiteral("startMs")).toLongLong(), 1000);
    QVERIFY(m_model->activeLineEndMs() <= 5000);
    QVERIFY(m_model->activeLineEndMs() > m_model->activeLineStartMs());

    // And it follows the line rather than being worked out once.
    m_publisher->setActiveLineIndex(1);
    QCOMPARE(m_model->activeWords().first().toMap().value(QStringLiteral("text")).toString(),
             QStringLiteral("Second"));

    // The instrumental line has a timestamp and no words.
    m_publisher->setActiveLineIndex(2);
    QVERIFY(m_model->activeWords().isEmpty());
}

void TestLyricsViewModel::givesTheWordsOnlyOfLinesThatSayWhenTheyAreSung() {
    m_publisher->beginTrack(makeTrack());
    m_publisher->setLyrics(core::LyricsDocument::synced(
        {{1000,
          QStringLiteral("First line"),
          {{1000, 0, QStringLiteral("First")}, {1700, 2400, QStringLiteral("line")}}},
         {5000, QStringLiteral("Second line")}}));

    // One list to a line, in step with the lines: the first's words, and an
    // empty one for the second, whose words nobody timed.
    const QVariantList lines = m_model->lineWords();
    QCOMPARE(lines.size(), m_model->lines().size());
    const QVariantList words = lines.at(0).toList();
    QCOMPARE(words.size(), 2);
    QCOMPARE(words.at(1).toMap().value(QStringLiteral("startMs")).toLongLong(), 1700);

    // Where a word's end is not said it is the next one's start.
    QCOMPARE(words.at(0).toMap().value(QStringLiteral("endMs")).toLongLong(), 1700);
    QCOMPARE(words.at(1).toMap().value(QStringLiteral("endMs")).toLongLong(), 2400);
    QVERIFY(lines.at(1).toList().isEmpty());
}

void TestLyricsViewModel::saysWhereTheWordsAreAheadOfTheSong() {
    playFirstLine();
    QCOMPARE(m_model->wordsNowMs(), m_model->positionNowMs());

    // Shown a little early, and later again by as much as the user asks;
    // the song itself is where it is.
    m_publisher->setAheadMs(150);
    m_clock->advanceMs(200);
    QCOMPARE(m_model->wordsNowMs(), 1350);
    m_publisher->setAheadMs(-850);
    QCOMPARE(m_model->wordsNowMs(), 350);
    QCOMPARE(m_model->positionNowMs(), 1200);
}

void TestLyricsViewModel::hasNoWordsForLyricsWithNoTimestamps() {
    m_publisher->beginTrack(makeTrack());
    m_publisher->setLyrics(core::LyricsDocument::plain(QStringLiteral("First line\nSecond line")));

    // Nothing says when a word of a plain file is sung, and nothing pretends
    // to: a style that needs timing falls back to one that does not.
    QVERIFY(m_model->activeWords().isEmpty());
    QCOMPARE(m_model->sungWordNow(), -1);
    QCOMPARE(m_model->sungFractionNow(), 0.0);
}

void TestLyricsViewModel::carriesThePositionForwardWhilePlaying() {
    playFirstLine();

    QCOMPARE(m_model->positionNowMs(), 1000);

    // Nobody sent anything; the clock moved, and so did the song.
    m_clock->advanceMs(640);
    QCOMPARE(m_model->positionNowMs(), 1640);

    // Until somebody says otherwise, which is what a seek is.
    m_publisher->setPositionMs(30000);
    QCOMPARE(m_model->positionNowMs(), 30000);

    m_clock->advanceMs(100);
    QCOMPARE(m_model->positionNowMs(), 30100);
}

void TestLyricsViewModel::leavesThePositionWhereItIsWhilePaused() {
    playFirstLine();
    m_clock->advanceMs(500);

    m_publisher->setPositionMs(1500);
    m_publisher->setPlaybackState(core::PlaybackState::Paused);

    m_clock->advanceMs(5000);

    // A paused song is exactly where it was left, however long ago that was.
    QCOMPARE(m_model->positionNowMs(), 1500);
}

void TestLyricsViewModel::takesThePositionUpWhereAPauseLeftIt() {
    playFirstLine();
    m_publisher->setPositionMs(1500);
    m_publisher->setPlaybackState(core::PlaybackState::Paused);
    m_clock->advanceMs(60000);

    // The position is told again as the song goes on, and as it is the one
    // it was, nothing is sent of it.
    m_publisher->setPositionMs(1500);
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    QCOMPARE(m_model->positionNowMs(), 1500);

    m_clock->advanceMs(200);
    QCOMPARE(m_model->positionNowMs(), 1700);
}

void TestLyricsViewModel::saysHowMuchOfTheSongHasBeenPlayed() {
    core::TrackInfo track = makeTrack();
    track.durationMs = 200000;

    // Nothing is playing yet, and nothing has been played.
    QCOMPARE(m_model->trackDurationMs(), 0);
    QCOMPARE(m_model->playedFractionNow(), 0.0);

    m_publisher->beginTrack(track);
    m_publisher->setLyrics(syncedDocument());
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    QCOMPARE(m_model->trackDurationMs(), 200000);

    QSignalSpy told(m_model.get(), &view::LyricsViewModel::positionTold);
    m_publisher->setPositionMs(50000);
    QCOMPARE(told.count(), 1);
    QCOMPARE(m_model->playedFractionNow(), 0.25);

    // By the clock and not by the words: no line changes here, and it moves.
    m_clock->advanceMs(2000);
    QCOMPARE(m_model->playedFractionNow(), 0.26);
    m_publisher->setActiveLineIndex(1);
    QCOMPARE(m_model->playedFractionNow(), 0.26);

    // Never more than all of it, however late the player says it is over.
    m_clock->advanceMs(500000);
    QCOMPARE(m_model->playedFractionNow(), 1.0);
}

void TestLyricsViewModel::goesByTheWordsWhereNobodySaysTheLength() {
    core::TrackInfo track = makeTrack();
    track.durationMs = 0;

    m_publisher->beginTrack(track);
    m_publisher->setPlaybackState(core::PlaybackState::Playing);
    m_publisher->setPositionMs(4500);
    QCOMPARE(m_model->playedFractionNow(), 0.0);

    // The last of them is at nine seconds, and an empty one.
    m_publisher->setLyrics(syncedDocument());
    QCOMPARE(m_model->playedFractionNow(), 0.5);

    // And nothing to go by in words that do not say when they are sung.
    m_publisher->setLyrics(core::LyricsDocument::plain(QStringLiteral("First line\nSecond line")));
    QCOMPARE(m_model->playedFractionNow(), 0.0);
}

void TestLyricsViewModel::fillsTheLineAsItIsSung() {
    playFirstLine();

    QCOMPARE(m_model->sungFractionNow(), 0.0);
    QCOMPARE(m_model->sungWordNow(), 0);

    // Partway through, and never backwards.
    qreal last = 0.0;
    for (int step = 0; step < 40; ++step) {
        m_clock->advanceMs(50);

        const qreal done = m_model->sungFractionNow();
        QVERIFY2(done >= last, qPrintable(QString::number(done)));
        last = done;
    }

    QVERIFY2(last > 0.0, "the line never filled");
    QVERIFY(last <= 1.0);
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

void TestLyricsViewModel::saysHowLightTheDesktopIs() {
    // Some cards are light on a light desktop and dark on a dark one. With
    // nothing known of the desktop it counts as dark.
    QSignalSpy spy(m_model.get(), &view::LyricsViewModel::backdropLightnessChanged);
    QCOMPARE(m_model->backdropLightness(), 0.0);

    // A plain colour, where there is no picture.
    m_model->setDesktopColor(QColor(Qt::white));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(m_model->backdropLightness(), 1.0);

    // The picture lies over the colour, and is what counts.
    const QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QImage half(64, 32, QImage::Format_RGB32);
    half.fill(Qt::black);
    for (int y = 0; y < half.height(); ++y) {
        for (int x = 0; x < half.width() / 2; ++x) {
            half.setPixelColor(x, y, Qt::white);
        }
    }
    const QString path = folder.filePath(QStringLiteral("half.png"));
    QVERIFY(half.save(path));
    m_model->setWallpaperUrl(QUrl::fromLocalFile(path));
    QCOMPARE(spy.count(), 2);
    QVERIFY(qAbs(m_model->backdropLightness() - 0.5) < 0.05);

    // Without the picture, the colour again.
    m_model->setWallpaperUrl(QUrl{});
    QCOMPARE(m_model->backdropLightness(), 1.0);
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
