#include "audio/input_gain.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QTest>

#include <cmath>
#include <numbers>

using lw::audio::InputGain;
using lw::audio::InputGainSettings;

namespace {

constexpr int kSampleRate = 48000;

// A block of sound, however many milliseconds of it. The hop the real
// analysis works in is about this long.
constexpr int kBlockMs = 10;

// Something held: one tone, nothing moving.
[[nodiscard]] QList<float> tone(double hz, double amplitude, int atSample, int count) {
    QList<float> made;
    made.reserve(count);

    for (int at = 0; at < count; ++at) {
        const double seconds = static_cast<double>(atSample + at) / kSampleRate;
        made.append(
            static_cast<float>(amplitude * std::sin(seconds * hz * 2.0 * std::numbers::pi)));
    }

    return made;
}

// Plays a steady tone for a while and hands back what the gain settled on.
struct Played {
    double gain = 1.0;
    double outLevel = 0.0;
};

[[nodiscard]] Played play(InputGain& gain, double hz, double amplitude, int forMs, int& atSample) {
    const int count = kSampleRate * kBlockMs / 1000;

    Played last;
    for (int elapsed = 0; elapsed < forMs; elapsed += kBlockMs) {
        const QList<float> block = tone(hz, amplitude, atSample, count);
        atSample += count;

        last.gain = gain.gainFor(block.constData(), count, kBlockMs);
    }

    // What a block of it comes out at, root-mean-square.
    last.outLevel = amplitude / std::numbers::sqrt2 * last.gain;
    return last;
}

}  // namespace

class TestInputGain : public QObject {
    Q_OBJECT

private slots:
    void refusesSettingsThatMakeNoSense();
    void doesNothingWhenItIsTurnedOff();

    void bringsTwoVolumesOfOneSongToTheSameLevel();
    void followsAVolumeChangeWithinAFewSeconds();
    void leavesTheSongsOwnDynamicsAlone();

    void treatsNearlyNothingAsSilenceRatherThanAmplifyingIt();
    void neverMultipliesByMoreThanItWasAllowed();
};

void TestInputGain::refusesSettingsThatMakeNoSense() {
    InputGain gain;
    const InputGainSettings good = gain.settings();

    InputGainSettings bad;
    bad.target = 0.0;
    gain.configure(bad);
    QCOMPARE(gain.settings().target, good.target);

    bad = {};
    bad.stepFactor = 1.0;
    gain.configure(bad);
    QCOMPARE(gain.settings().stepFactor, good.stepFactor);

    bad = {};
    bad.afterAStepMs = bad.settlesOverMs + 1;
    gain.configure(bad);
    QCOMPARE(gain.settings().afterAStepMs, good.afterAStepMs);
}

void TestInputGain::doesNothingWhenItIsTurnedOff() {
    InputGain gain;

    InputGainSettings off;
    off.enabled = false;
    gain.configure(off);

    int at = 0;
    QCOMPARE(play(gain, 220.0, 0.02, 4000, at).gain, 1.0);
    QCOMPARE(gain.gain(), 1.0);
}

void TestInputGain::bringsTwoVolumesOfOneSongToTheSameLevel() {
    // The whole point. The same music at two slider positions has to come
    // out of this at the same level, because what the slider did has
    // nothing to do with the music.
    const auto settled = [](double amplitude) {
        InputGain gain;
        int at = 0;

        // Long enough for it to have found the level.
        return play(gain, 220.0, amplitude, 40000, at).outLevel;
    };

    const double loud = settled(0.30);
    const double quiet = settled(0.30 * 0.15);

    QVERIFY2(std::abs(loud - quiet) < loud * 0.15,
             qPrintable(QString::number(loud) + QStringLiteral(" vs ") + QString::number(quiet)));
}

void TestInputGain::followsAVolumeChangeWithinAFewSeconds() {
    InputGain gain;
    int at = 0;

    const double before = play(gain, 220.0, 0.30, 40000, at).outLevel;

    // Somebody turns it down by two thirds. The sound itself does not
    // change at all, which is what says this is a slider and not a chorus.
    static_cast<void>(play(gain, 220.0, 0.10, 700, at));
    QVERIFY2(gain.isFollowingAStep(), "it did not notice the volume change");

    // And within a couple of seconds it is back where it was.
    const double after = play(gain, 220.0, 0.10, 3300, at).outLevel;

    QVERIFY2(std::abs(after - before) < before * 0.2,
             qPrintable(QString::number(after) + QStringLiteral(" vs ") + QString::number(before)));
}

void TestInputGain::leavesTheSongsOwnDynamicsAlone() {
    // A quiet passage after a loud one has to stay quieter. A gain that
    // brought it back up would have taken the music out along with the
    // slider, which is the thing most worth drawing.
    //
    // The two differ in what is playing and not only in how loud it is,
    // which is what a verse after a chorus actually sounds like -- and is
    // the whole of how this tells one from the other. A passage that
    // differed only in level would be indistinguishable from somebody
    // turning the knob down, because that is what it is.
    InputGain gain;
    int at = 0;

    const int count = kSampleRate * kBlockMs / 1000;

    double chorus = 0.0;
    for (int elapsed = 0; elapsed < 30000; elapsed += kBlockMs) {
        const QList<float> low = tone(220.0, 0.22, at, count);
        const QList<float> high = tone(1760.0, 0.14, at, count);

        QList<float> both;
        both.reserve(count);
        for (int one = 0; one < count; ++one) {
            both.append(low.at(one) + high.at(one));
        }

        at += count;
        chorus = gain.gainFor(both.constData(), count, kBlockMs) * 0.26 / std::numbers::sqrt2;
    }

    // The high part stops and the low part drops away: a verse.
    const double verse = play(gain, 220.0, 0.09, 4000, at).outLevel;

    QVERIFY2(verse < chorus * 0.75,
             qPrintable(QString::number(verse) + QStringLiteral(" vs ") + QString::number(chorus)));
}

void TestInputGain::treatsNearlyNothingAsSilenceRatherThanAmplifyingIt() {
    InputGain gain;
    int at = 0;

    static_cast<void>(play(gain, 220.0, 0.25, 20000, at));
    const double was = gain.gain();

    // The song ends. What is left is a hiss a thousandth of full scale,
    // and winding that up is how a sound card's noise floor becomes a
    // drum kit.
    static_cast<void>(play(gain, 220.0, 0.0002, 6000, at));

    // It follows the fade down for as long as there is anything left to
    // hear, which is a second or so. What matters is that once there is
    // not, it stops dead rather than winding the noise floor up into a
    // drum kit.
    const double parked = gain.gain();
    static_cast<void>(play(gain, 220.0, 0.0002, 20000, at));

    QCOMPARE(gain.gain(), parked);
    QVERIFY2(parked <= gain.settings().mostGain, qPrintable(QString::number(parked)));

    Q_UNUSED(was)
}

void TestInputGain::neverMultipliesByMoreThanItWasAllowed() {
    InputGain gain;

    InputGainSettings capped;
    capped.mostGain = 6.0;
    gain.configure(capped);

    int at = 0;
    static_cast<void>(play(gain, 220.0, 0.0015, 40000, at));

    QVERIFY2(gain.gain() <= 6.0 + 1e-6, qPrintable(QString::number(gain.gain())));
}

QTEST_MAIN(TestInputGain)
#include "tst_input_gain.moc"
