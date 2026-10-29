#include "core/i_rhythm_source.h"
#include "style/spectrum_bars.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTest>
#include <QtGlobal>

#include <cmath>

using lw::core::RhythmFrame;
using lw::style::SpectrumBars;
using lw::style::SpectrumSettings;

namespace {

// One analyser frame: the spectrum, as however many bands are asked for.
[[nodiscard]] RhythmFrame spectrum(const QList<qreal>& bins) {
    RhythmFrame frame;
    frame.bins = bins;
    return frame;
}

// A spectrum of the shape every real one has: loudest at the bottom and a
// fraction of that at the top. The bands are already log-spaced by the time
// they reach here, which is why the slope is a slope rather than a cliff.
[[nodiscard]] RhythmFrame sloping(qreal loudness) {
    QList<qreal> bins;
    for (int bin = 0; bin < 16; ++bin) {
        const qreal along = static_cast<qreal>(bin) / 15.0;
        bins.append(loudness * (1.0 - 0.75 * along));
    }
    return spectrum(bins);
}

[[nodiscard]] SpectrumSettings someBars(int count = 16) {
    SpectrumSettings settings;
    settings.count = count;
    return settings;
}

void play(SpectrumBars& bars, const RhythmFrame& frame, bool active, int forMs) {
    for (int elapsed = 0; elapsed < forMs; elapsed += 16) {
        bars.advance(frame, active, 16);
    }
}

}  // namespace

class TestSpectrumBars : public QObject {
    Q_OBJECT

private slots:
    void standsAtNothingUntilSomethingPlays();
    void followsTheSpectrum();
    void givesTheQuietEndAsMuchRoomAsTheLoudOne();
    void fillsTheScreenForAQuietSongToo();
    void risesFasterThanItFalls();
    void leavesAMarkAtTheTopThatFallsOnItsOwn();
    void leavesNoMarkWhenNobodyAskedForOne();
    void putsTheBassInTheMiddleWhenMirrored();
    void fallsToNothingWhenTheMusicStops();
    void forgetsEverythingWhenTheCountChanges();
};

void TestSpectrumBars::standsAtNothingUntilSomethingPlays() {
    SpectrumBars bars;
    bars.configure(someBars());

    play(bars, sloping(0.8), false, 500);

    for (int bar = 0; bar < 16; ++bar) {
        QCOMPARE(bars.heightOf(bar), 0.0);
    }

    QVERIFY(bars.isAtRest());
}

void TestSpectrumBars::followsTheSpectrum() {
    SpectrumBars bars;
    bars.configure(someBars());

    // Only the bottom of the spectrum is making any noise.
    QList<qreal> bins;
    for (int bin = 0; bin < 16; ++bin) {
        bins.append(bin < 4 ? 0.9 : 0.0);
    }

    play(bars, spectrum(bins), true, 600);

    QVERIFY2(bars.heightOf(0) > 0.6, qPrintable(QString::number(bars.heightOf(0))));
    QVERIFY2(bars.heightOf(15) < 0.2, qPrintable(QString::number(bars.heightOf(15))));
}

void TestSpectrumBars::givesTheQuietEndAsMuchRoomAsTheLoudOne() {
    SpectrumBars bars;
    bars.configure(someBars());

    // A real spectrum: the treble is a fraction of the bass. Drawn straight
    // from the bands that is a slope that barely moves at one end.
    play(bars, sloping(0.9), true, 1200);

    QVERIFY2(bars.heightOf(15) > 0.6, qPrintable(QString::number(bars.heightOf(15))));
    QVERIFY2(bars.heightOf(0) > 0.6, qPrintable(QString::number(bars.heightOf(0))));
}

void TestSpectrumBars::fillsTheScreenForAQuietSongToo() {
    SpectrumBars loud;
    SpectrumBars quiet;
    loud.configure(someBars());
    quiet.configure(someBars());

    play(loud, sloping(0.9), true, 1500);
    play(quiet, sloping(0.08), true, 1500);

    // Each bar measures itself against its own recent loudest, so a quiet
    // song is a row of bars rather than a line along the bottom.
    QVERIFY2(quiet.heightOf(3) > 0.6, qPrintable(QString::number(quiet.heightOf(3))));
    QVERIFY(std::abs(quiet.heightOf(3) - loud.heightOf(3)) < 0.25);
}

void TestSpectrumBars::risesFasterThanItFalls() {
    SpectrumSettings settings = someBars();
    settings.riseMs = 60;
    settings.fallMs = 600;

    SpectrumBars bars;
    bars.configure(settings);

    // Up to its own loudest first, so what is measured is the rise and the
    // fall rather than the scaling.
    play(bars, sloping(0.9), true, 1500);

    const qreal full = bars.heightOf(2);
    QVERIFY(full > 0.6);

    play(bars, sloping(0.0), true, settings.riseMs);
    const qreal afterARise = bars.heightOf(2);

    play(bars, sloping(0.9), true, settings.riseMs);
    const qreal back = bars.heightOf(2);

    // It came back up in the time it had only partly fallen in.
    QVERIFY2(afterARise > 0.1, qPrintable(QString::number(afterARise)));
    QVERIFY2(back > full * 0.6, qPrintable(QString::number(back)));
}

void TestSpectrumBars::leavesAMarkAtTheTopThatFallsOnItsOwn() {
    SpectrumBars bars;
    bars.configure(someBars());

    play(bars, sloping(0.9), true, 1500);
    const qreal high = bars.heightOf(2);

    // The sound stops; the bar drops and the mark stays up for a moment.
    play(bars, sloping(0.0), true, 300);

    QVERIFY2(bars.peakOf(2) > bars.heightOf(2) + 0.1, qPrintable(QString::number(bars.peakOf(2))));
    QVERIFY(bars.peakOf(2) <= high + 0.001);

    // And then comes down itself.
    play(bars, sloping(0.0), true, SpectrumBars::kPeakRestsMs + SpectrumBars::kPeakFallsMs);
    QCOMPARE(bars.peakOf(2), 0.0);
}

void TestSpectrumBars::leavesNoMarkWhenNobodyAskedForOne() {
    SpectrumSettings settings = someBars();
    settings.peaks = false;

    SpectrumBars bars;
    bars.configure(settings);

    play(bars, sloping(0.9), true, 1000);
    play(bars, sloping(0.0), true, 200);

    QCOMPARE(bars.peakOf(2), bars.heightOf(2));
}

void TestSpectrumBars::putsTheBassInTheMiddleWhenMirrored() {
    SpectrumSettings settings = someBars();
    settings.mirrored = true;

    SpectrumBars bars;
    bars.configure(settings);

    QList<qreal> bins;
    for (int bin = 0; bin < 16; ++bin) {
        bins.append(bin < 3 ? 0.9 : 0.0);
    }

    play(bars, spectrum(bins), true, 800);

    // The bass meets in the middle and the treble runs out to both ends,
    // which is the point of mirroring it.
    QVERIFY2(bars.heightOf(8) > 0.6, qPrintable(QString::number(bars.heightOf(8))));
    QVERIFY2(bars.heightOf(0) < 0.2, qPrintable(QString::number(bars.heightOf(0))));
    QVERIFY2(bars.heightOf(15) < 0.2, qPrintable(QString::number(bars.heightOf(15))));
}

void TestSpectrumBars::fallsToNothingWhenTheMusicStops() {
    SpectrumBars bars;
    bars.configure(someBars());

    play(bars, sloping(0.9), true, 1000);
    QVERIFY(!bars.isAtRest());

    // Nothing is listening any more, so the row goes down and stays down.
    play(bars, sloping(0.9), false, 4000);

    QVERIFY2(bars.isAtRest(), qPrintable(QString::number(bars.heightOf(2))));
    for (int bar = 0; bar < 16; ++bar) {
        QCOMPARE(bars.heightOf(bar), 0.0);
        QCOMPARE(bars.peakOf(bar), 0.0);
    }
}

void TestSpectrumBars::forgetsEverythingWhenTheCountChanges() {
    SpectrumBars bars;
    bars.configure(someBars(16));
    play(bars, sloping(0.9), true, 800);

    bars.configure(someBars(64));

    // A different row is a different row, not the old one with more beside
    // it.
    for (int bar = 0; bar < 64; ++bar) {
        QCOMPARE(bars.heightOf(bar), 0.0);
    }

    // And asking about one that is not there is quiet rather than a crash.
    QCOMPARE(bars.heightOf(64), 0.0);
    QCOMPARE(bars.heightOf(-1), 0.0);
    QCOMPARE(bars.peakOf(900), 0.0);
}

QTEST_MAIN(TestSpectrumBars)
#include "tst_spectrum_bars.moc"
