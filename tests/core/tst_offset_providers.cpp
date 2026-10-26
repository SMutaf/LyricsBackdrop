#include "core/composite_offset_provider.h"
#include "core/manual_offset_provider.h"
#include "core/track_info.h"

#include <QObject>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace lw::core;

namespace {

TrackInfo makeTrack(const QString& title) {
    TrackInfo track;
    track.title = title;
    track.artist = QStringLiteral("First Artist");
    return track;
}

// A stand-in for the kind of provider that is meant to be added later: one
// that answers differently depending on the track, the way a remembered per
// track correction or an automatic estimator would.
class PerTrackOffsetProvider final : public IOffsetProvider {
    Q_OBJECT

public:
    void setOffsetFor(const QString& title, qint64 offsetMs) {
        m_offsets.insert(title, offsetMs);
        emit offsetChanged();
    }

    [[nodiscard]] qint64 offsetMsFor(const TrackInfo& track) const override {
        return m_offsets.value(track.title, 0);
    }

private:
    QMap<QString, qint64> m_offsets;
};

}  // namespace

class TestOffsetProviders : public QObject {
    Q_OBJECT

private slots:
    void manualProviderStartsAtZero();
    void manualProviderAnswersTheSameForEveryTrack();
    void manualProviderSignalsOnlyRealChanges();

    void compositeOfNothingIsZero();
    void compositeAddsItsProviders();
    void compositeRespectsPerTrackProviders();
    void compositeIgnoresNullAndDuplicateProviders();
    void compositeForwardsChanges();
    void compositeDropsRemovedProviders();
    void compositeSurvivesAProviderBeingDestroyed();
};

void TestOffsetProviders::manualProviderStartsAtZero() {
    const ManualOffsetProvider provider;
    QCOMPARE(provider.offsetMs(), 0);
    QCOMPARE(provider.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 0);
}

void TestOffsetProviders::manualProviderAnswersTheSameForEveryTrack() {
    ManualOffsetProvider provider{300};

    QCOMPARE(provider.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 300);
    QCOMPARE(provider.offsetMsFor(makeTrack(QStringLiteral("Second Song"))), 300);

    provider.setOffsetMs(-250);
    QCOMPARE(provider.offsetMsFor(makeTrack(QStringLiteral("First Song"))), -250);
}

void TestOffsetProviders::manualProviderSignalsOnlyRealChanges() {
    ManualOffsetProvider provider;
    QSignalSpy spy(&provider, &IOffsetProvider::offsetChanged);
    QVERIFY(spy.isValid());

    provider.setOffsetMs(0);
    QCOMPARE(spy.count(), 0);

    provider.setOffsetMs(300);
    QCOMPARE(spy.count(), 1);

    provider.setOffsetMs(300);
    QCOMPARE(spy.count(), 1);
}

void TestOffsetProviders::compositeOfNothingIsZero() {
    const CompositeOffsetProvider composite;
    QCOMPARE(composite.providerCount(), 0);
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 0);
}

void TestOffsetProviders::compositeAddsItsProviders() {
    ManualOffsetProvider manual{300};
    ManualOffsetProvider another{-100};

    CompositeOffsetProvider composite;
    composite.addProvider(&manual);
    composite.addProvider(&another);

    QCOMPARE(composite.providerCount(), 2);
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 200);

    manual.setOffsetMs(500);
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 400);
}

void TestOffsetProviders::compositeRespectsPerTrackProviders() {
    ManualOffsetProvider manual{100};
    PerTrackOffsetProvider perTrack;
    perTrack.setOffsetFor(QStringLiteral("Second Song"), 400);

    CompositeOffsetProvider composite;
    composite.addProvider(&manual);
    composite.addProvider(&perTrack);

    // This is the shape the brief asks for: the engine asks one provider, and
    // whether the answer is global, per track or estimated is invisible to it.
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 100);
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("Second Song"))), 500);
}

void TestOffsetProviders::compositeIgnoresNullAndDuplicateProviders() {
    ManualOffsetProvider manual{300};
    CompositeOffsetProvider composite;

    composite.addProvider(nullptr);
    QCOMPARE(composite.providerCount(), 0);

    composite.addProvider(&composite);
    QCOMPARE(composite.providerCount(), 0);

    composite.addProvider(&manual);
    composite.addProvider(&manual);
    QCOMPARE(composite.providerCount(), 1);
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 300);
}

void TestOffsetProviders::compositeForwardsChanges() {
    ManualOffsetProvider manual;
    CompositeOffsetProvider composite;

    QSignalSpy spy(&composite, &IOffsetProvider::offsetChanged);
    QVERIFY(spy.isValid());

    composite.addProvider(&manual);
    QCOMPARE(spy.count(), 1);

    manual.setOffsetMs(300);
    QCOMPARE(spy.count(), 2);
}

void TestOffsetProviders::compositeDropsRemovedProviders() {
    ManualOffsetProvider manual{300};
    CompositeOffsetProvider composite;
    composite.addProvider(&manual);

    composite.removeProvider(&manual);
    QCOMPARE(composite.providerCount(), 0);
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 0);

    QSignalSpy spy(&composite, &IOffsetProvider::offsetChanged);
    manual.setOffsetMs(900);
    QCOMPARE(spy.count(), 0);
}

void TestOffsetProviders::compositeSurvivesAProviderBeingDestroyed() {
    CompositeOffsetProvider composite;

    {
        ManualOffsetProvider temporary{300};
        composite.addProvider(&temporary);
        QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 300);
    }

    // A provider that goes away must not leave a dangling pointer behind.
    QCOMPARE(composite.providerCount(), 0);
    QCOMPARE(composite.offsetMsFor(makeTrack(QStringLiteral("First Song"))), 0);
}

QTEST_GUILESS_MAIN(TestOffsetProviders)

#include "tst_offset_providers.moc"
