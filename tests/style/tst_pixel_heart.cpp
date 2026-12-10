#include "style/pixel_heart.h"

#include <QtTest>

#include <cmath>

using lw::core::RhythmFrame;
using lw::style::PixelHeart;
using lw::style::PixelHeartSettings;

namespace {

// A song playing: something heard, and the music state saying so.
RhythmFrame playing(qreal beat = 0.0, qreal drop = 0.0) {
    RhythmFrame frame;
    frame.bass = 0.5;
    frame.mid = 0.4;
    frame.treble = 0.3;
    frame.beatStrength = beat;
    frame.music.silent = false;
    frame.music.intensity = 0.6;
    frame.music.drop = drop;
    return frame;
}

void run(PixelHeart& heart, const RhythmFrame& frame, int ms, bool active = true) {
    for (int t = 0; t < ms; t += 16) {
        heart.advance(frame, active, 16);
    }
}

// What is drawn of the heart itself: the first squares, one per pixel.
QList<qreal> heartSquares(const PixelHeart& heart) {
    return heart.squares().mid(0, heart.pixelCount() * PixelHeart::kNumbersPerSquare);
}

}  // namespace

class TestPixelHeart : public QObject {
    Q_OBJECT

private slots:
    void isAHeartOnItsGrid();
    void isTheSameHeartBothSides();
    void aBeatShakesItAndItComesHome();
    void answersABeatInTheFrameItIsHeard();
    void aDropThrowsPixelsOffIt();
    void eachDrumDoesItsOwnThing();
    void neverLosesMuchOfItself();
    void sparksGoAway();
    void beatsOnItsOwnWhenNothingPlays();
    void takesTheNumberOfPixelsItIsGiven();
};

void TestPixelHeart::isAHeartOnItsGrid() {
    PixelHeart heart;
    QCOMPARE(heart.across(), 19);
    QVERIFY(heart.down() > 10);

    // A heart fills a good share of its box, but not all of it.
    const int box = heart.across() * heart.down();
    QVERIFY(heart.pixelCount() > box / 3);
    QVERIFY(heart.pixelCount() < box);

    // At rest, every square is where it belongs: on a half-pixel, the
    // middle of a pixel of the grid, since the grid is odd across.
    const QList<qreal> squares = heartSquares(heart);
    for (qsizetype i = 0; i < squares.size(); i += PixelHeart::kNumbersPerSquare) {
        const qreal x = squares.at(i);
        QVERIFY2(std::abs(x - std::round(x)) < 1.0e-9, "a pixel is off its column");
    }

    // All four shades are used.
    QSet<int> shades;
    for (qsizetype i = 3; i < squares.size(); i += PixelHeart::kNumbersPerSquare) {
        shades.insert(static_cast<int>(squares.at(i)));
    }
    QCOMPARE(shades.size(), 4);
}

void TestPixelHeart::isTheSameHeartBothSides() {
    PixelHeart heart;
    QSet<QPair<qreal, qreal>> places;
    const QList<qreal> squares = heartSquares(heart);
    for (qsizetype i = 0; i < squares.size(); i += PixelHeart::kNumbersPerSquare) {
        places.insert({squares.at(i), squares.at(i + 1)});
    }

    for (const auto& place : places) {
        QVERIFY2(places.contains({-place.first, place.second}), "the heart is lopsided");
    }
}

void TestPixelHeart::aBeatShakesItAndItComesHome() {
    PixelHeart heart;
    run(heart, playing(), 500);
    QVERIFY(heart.furthestOut() < 0.05);

    heart.advance(playing(0.9), true, 16);
    run(heart, playing(), 80);

    // Shaken, a pixel's width or so at most for an ordinary beat...
    QVERIFY(heart.furthestOut() > 0.1);
    QVERIFY2(heart.furthestOut() < 3.0, "an ordinary beat threw the heart apart");

    // ...and a second later back where it was.
    run(heart, playing(), 1500);
    QVERIFY(heart.furthestOut() < 0.05);
}

void TestPixelHeart::answersABeatInTheFrameItIsHeard() {
    PixelHeart heart;
    RhythmFrame quiet = playing();
    quiet.bass = 0.0;
    run(heart, quiet, 500);
    const qreal before = heart.swell();
    const qreal stillBefore = heart.furthestOut();

    // One frame, and the beat is already on the heart: it has swelled and
    // its pixels are out. A spring that only took the push peaked a
    // seventh of a second later, which anyone could see was late.
    RhythmFrame struck = quiet;
    struck.beatStrength = 0.8;
    heart.advance(struck, true, 16);

    QVERIFY(heart.swell() > before + 0.05);
    QVERIFY(heart.furthestOut() > stillBefore + 0.05);
}

void TestPixelHeart::eachDrumDoesItsOwnThing() {
    RhythmFrame quiet = playing();
    quiet.bass = 0.0;
    quiet.music.intensity = 0.0;  // no trickle of sparks between hits

    // The kick: the heart swells in the frame it is heard, and nothing
    // flies off it.
    {
        PixelHeart heart;
        run(heart, quiet, 500);
        const qreal before = heart.swell();
        const int sparks = heart.sparkCount();

        RhythmFrame kick = quiet;
        kick.kick = 0.9;
        heart.advance(kick, true, 16);

        QVERIFY(heart.swell() > before + 0.05);
        QCOMPARE(heart.sparkCount(), sparks);
    }

    // The snare: pixels are thrown off the heart.
    {
        PixelHeart heart;
        run(heart, quiet, 500);
        const int sparks = heart.sparkCount();

        RhythmFrame snare = quiet;
        snare.snare = 0.9;
        heart.advance(snare, true, 16);

        QVERIFY(heart.sparkCount() > sparks + 3);
    }

    // The hi-hat: a few glints, which leave the heart whole.
    {
        PixelHeart heart;
        run(heart, quiet, 500);
        const int sparks = heart.sparkCount();
        const int drawn = static_cast<int>(heart.squares().size()) -
                          sparks * PixelHeart::kNumbersPerSquare;

        RhythmFrame hat = quiet;
        hat.hat = 0.9;
        heart.advance(hat, true, 16);

        QVERIFY(heart.sparkCount() > sparks);
        const QList<qreal> all = heart.squares();
        QCOMPARE(static_cast<int>(all.size()) - heart.sparkCount() * PixelHeart::kNumbersPerSquare,
                 drawn);
    }
}

void TestPixelHeart::aDropThrowsPixelsOffIt() {
    PixelHeart heart;
    run(heart, playing(), 500);
    const int before = heart.sparkCount();

    heart.advance(playing(0.0, 0.9), true, 16);
    QVERIFY(heart.sparkCount() > before + 40);
}

void TestPixelHeart::neverLosesMuchOfItself() {
    PixelHeart heart;
    run(heart, playing(), 200);

    // Drop after drop: whatever flies off, most of the heart is still drawn.
    for (int n = 0; n < 6; ++n) {
        heart.advance(playing(0.0, 0.9), true, 16);
        heart.advance(playing(0.0, 0.0), true, 16);

        int drawn = 0;
        const QList<qreal> squares = heart.squares();
        const int all = static_cast<int>(squares.size()) / PixelHeart::kNumbersPerSquare;
        for (int i = 0; i < all - heart.sparkCount(); ++i) {
            ++drawn;
        }
        QVERIFY2(drawn >= heart.pixelCount() * 0.85, "too much of the heart flew away");
    }
}

void TestPixelHeart::sparksGoAway() {
    PixelHeart heart;
    heart.advance(playing(0.0, 0.9), true, 16);
    QVERIFY(heart.sparkCount() > 0);

    // Stopped, they burn out within a couple of seconds.
    run(heart, RhythmFrame{}, 2500, false);
    QVERIFY(heart.sparkCount() <= 2);
}

void TestPixelHeart::beatsOnItsOwnWhenNothingPlays() {
    PixelHeart heart;

    qreal biggest = 1.0;
    qreal smallest = 2.0;
    for (int t = 0; t < 3000; t += 16) {
        heart.advance(RhythmFrame{}, false, 16);
        biggest = std::max(biggest, heart.swell());
        smallest = std::min(smallest, heart.swell());
    }

    // It swells and falls back, gently.
    QVERIFY(biggest > 1.01);
    QVERIFY(biggest < 1.1);
    QVERIFY(smallest < 1.005);

    // And it is never at rest, or nothing would ask it to beat.
    QVERIFY(!heart.isAtRest());
}

void TestPixelHeart::takesTheNumberOfPixelsItIsGiven() {
    PixelHeart heart;
    PixelHeartSettings settings;
    settings.cells = 30;
    heart.configure(settings);

    // Made odd, so the heart has a middle column.
    QCOMPARE(heart.across(), 31);

    settings.cells = 1000;
    heart.configure(settings);
    QCOMPARE(heart.across(), PixelHeart::kMostCells);
}

QTEST_GUILESS_MAIN(TestPixelHeart)
#include "tst_pixel_heart.moc"
