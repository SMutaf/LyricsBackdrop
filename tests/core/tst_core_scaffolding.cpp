#include <QObject>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>

// Smoke test for the build scaffolding: it proves that Qt Test, the Qt event
// loop and QSignalSpy are wired up correctly before any real module exists.
class TestCoreScaffolding : public QObject {
    Q_OBJECT

private slots:
    void singleShotTimerEmitsOnce();
};

void TestCoreScaffolding::singleShotTimerEmitsOnce() {
    QTimer timer;
    timer.setSingleShot(true);
    timer.setInterval(0);

    QSignalSpy spy(&timer, &QTimer::timeout);
    QVERIFY(spy.isValid());

    timer.start();

    QVERIFY(spy.wait(1000));
    QCOMPARE(spy.count(), 1);
}

QTEST_MAIN(TestCoreScaffolding)

#include "tst_core_scaffolding.moc"
