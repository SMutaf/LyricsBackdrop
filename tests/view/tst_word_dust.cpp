#include "view/qml_types.h"
#include "view/word_dust_item.h"

#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QVariantList>
#include <QVariantMap>

using lw::view::WordDustItem;

namespace {

[[nodiscard]] QVariantMap lineOf(int number, const QStringList& words, double size) {
    QVariantList told;
    double x = 0;
    for (const QString& word : words) {
        told.append(QVariantMap{{QStringLiteral("t"), word},
                                {QStringLiteral("x"), x},
                                {QStringLiteral("y"), 0},
                                {QStringLiteral("size"), size},
                                {QStringLiteral("comes"), 1.0}});
        x += size * 3;
    }
    return {{QStringLiteral("line"), number}, {QStringLiteral("out"), 4.0}, {QStringLiteral("words"), told}};
}

}  // namespace

// The motes that gather into words. How they move is a picture and is looked
// at; how many of them a line gets is a number.
class TestWordDust : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void givesALineMotesForItsLetters();
    void neverGivesALineMoreThanThereAre();
    void forgetsALineNoLongerAskedFor();
    void takesNothingForNoWords();
};

// The faces compiled in come with the types: there may be none otherwise.
void TestWordDust::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestWordDust::givesALineMotesForItsLetters() {
    WordDustItem dust;
    dust.setFamily(QStringLiteral("Archivo Black"));
    dust.setLines({lineOf(3, {QStringLiteral("paper")}, 90),
                   lineOf(4, {QStringLiteral("paper"), QStringLiteral("boats")}, 90)});

    QVERIFY2(dust.motesIn(3) > 80, qPrintable(QString::number(dust.motesIn(3))));
    QVERIFY(dust.motesIn(4) > dust.motesIn(3));
}

void TestWordDust::neverGivesALineMoreThanThereAre() {
    WordDustItem dust;
    dust.setFamily(QStringLiteral("Archivo Black"));
    dust.setLines({lineOf(0, QStringList(30, QStringLiteral("everything")), 120)});

    QVERIFY(dust.motesIn(0) > WordDustItem::kMostInALine / 2);
    QVERIFY(dust.motesIn(0) <= WordDustItem::kMostInALine);
}

void TestWordDust::forgetsALineNoLongerAskedFor() {
    WordDustItem dust;
    QSignalSpy changed(&dust, &WordDustItem::linesChanged);
    const QVariantMap kept = lineOf(1, {QStringLiteral("lantern")}, 80);

    dust.setLines({lineOf(0, {QStringLiteral("harbour")}, 80), kept});
    const int motes = dust.motesIn(1);
    dust.setLines({kept});
    QCOMPARE(changed.count(), 2);
    QCOMPARE(dust.motesIn(0), 0);
    QCOMPARE(dust.motesIn(1), motes);

    // Told the same again, there is nothing to do.
    dust.setLines({kept});
    QCOMPARE(changed.count(), 2);
}

void TestWordDust::takesNothingForNoWords() {
    WordDustItem dust;
    dust.setLines({lineOf(0, {}, 80), lineOf(1, {QString{}}, 80), lineOf(2, {QStringLiteral("tiny")}, 1)});

    QCOMPARE(dust.motesIn(0), 0);
    QCOMPARE(dust.motesIn(1), 0);
    QCOMPARE(dust.motesIn(2), 0);
}

QTEST_MAIN(TestWordDust)
#include "tst_word_dust.moc"
