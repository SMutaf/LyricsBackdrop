#include "view/qml_types.h"

#include <QByteArray>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <map>
#include <memory>

namespace {

// The two scripts, with a way in from here. A text is as wide as it has
// letters, so that what comes out can be worked out by hand.
const QByteArray kWayIn = R"(
import QtQml
import "qrc:/lw/view/lyricstyles/singing.js" as Singing
import "qrc:/lw/view/lyricstyles/linestyle.js" as Line

QtObject {
    function lines(texts, times, timings) {
        return Singing.linesOf(texts, times, timings).map(line => ({
            text: line.text, s: line.s, out: line.out === Infinity ? -1 : line.out,
            next: line.next === Infinity ? -1 : line.next, rest: line.rest, timed: line.timed,
            words: line.words.map(word => word.t), places: line.words.map(word => word.f) }));
    }
    function currentOf(texts, times, at) {
        return Singing.currentOf(Singing.linesOf(texts, times, []), at);
    }
    function placed(text, how) {
        const words = text.split(" ").map((t, i) => ({ t: t, i: i }));
        const set = Singing.set(words, t => t.length, how);
        return { size: set.size, rows: set.rows, width: set.width, height: set.height,
                 words: set.words.map(word => ({ t: word.t, x: word.x, y: word.y, w: word.w })) };
    }
    function longestWord(text) { return Line.longestWord(text); }
}
)";

}  // namespace

// What the lyric styles that follow each word share.
class TestSinging : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void readsASongAsLinesAndWords();
    void leavesTheEmptyLinesOut();
    void takesALineWithoutWordTimesAsALine();
    void findsTheLineBeingSung();

    void setsWordsInsideTheRoomGiven_data();
    void setsWordsInsideTheRoomGiven();
    void setsRowsAboutAsLongAsEachOther();
    void setsWordsTheWayTheyAreRead_data();
    void setsWordsTheWayTheyAreRead();

    void findsTheLongestWord();

private:
    [[nodiscard]] QVariant call(const char* name, const QVariantList& with = {}) const;

    QQmlEngine m_engine;
    std::unique_ptr<QObject> m_scripts;
};

QVariant TestSinging::call(const char* name, const QVariantList& with) const {
    QVariant answer;
    const auto arg = [&with](int i) { return with.value(i); };
    bool ran = false;
    switch (with.size()) {
    case 0:
        ran = QMetaObject::invokeMethod(m_scripts.get(), name, Q_RETURN_ARG(QVariant, answer));
        break;
    case 1:
        ran = QMetaObject::invokeMethod(m_scripts.get(), name, Q_RETURN_ARG(QVariant, answer),
                                        Q_ARG(QVariant, arg(0)));
        break;
    case 2:
        ran = QMetaObject::invokeMethod(m_scripts.get(), name, Q_RETURN_ARG(QVariant, answer),
                                        Q_ARG(QVariant, arg(0)), Q_ARG(QVariant, arg(1)));
        break;
    default:
        ran = QMetaObject::invokeMethod(m_scripts.get(), name, Q_RETURN_ARG(QVariant, answer),
                                        Q_ARG(QVariant, arg(0)), Q_ARG(QVariant, arg(1)),
                                        Q_ARG(QVariant, arg(2)));
        break;
    }
    if (!ran) {
        qWarning("could not call %s", name);
    }
    return answer;
}

void TestSinging::initTestCase() {
    lw::view::registerQmlTypes();

    QQmlComponent component(&m_engine);
    component.setData(kWayIn, QUrl(QStringLiteral("qrc:/lw/view/singing_test.qml")));
    m_scripts.reset(component.create());
    QVERIFY2(m_scripts != nullptr, qPrintable(component.errorString()));
}

void TestSinging::readsASongAsLinesAndWords() {
    const auto word = [](const char* text, int from, int to) {
        return QVariantMap{{QStringLiteral("text"), QString::fromLatin1(text)},
                           {QStringLiteral("startMs"), from},
                           {QStringLiteral("endMs"), to}};
    };
    const QVariantList timings{QVariantList{word("paper", 1000, 1400), word("boats", 1400, 1900)}, QVariantList{}};
    const QVariantList lines = call("lines", {QStringList{QStringLiteral("paper boats"), QStringLiteral("go by slowly")},
                                              QVariantList{1000, 3000}, timings})
                                   .toList();

    QCOMPARE(lines.size(), 2);
    const QVariantMap first = lines.at(0).toMap();
    QCOMPARE(first.value(QStringLiteral("timed")).toBool(), true);
    QCOMPARE(first.value(QStringLiteral("s")).toDouble(), 1.0);
    QCOMPARE(first.value(QStringLiteral("out")).toDouble(), 3.0);
    QCOMPARE(first.value(QStringLiteral("next")).toDouble(), 3.0);
    QCOMPARE(first.value(QStringLiteral("rest")).toDouble(), 0.0);

    // The words are counted through the song and not only through the line.
    const QVariantMap second = lines.at(1).toMap();
    QCOMPARE(second.value(QStringLiteral("places")).toList(), (QVariantList{2, 3, 4}));
    QCOMPARE(second.value(QStringLiteral("next")).toDouble(), -1.0);
}

void TestSinging::leavesTheEmptyLinesOut() {
    const QVariantList lines =
        call("lines", {QStringList{QString{}, QStringLiteral("one"), QString{}, QString{}, QStringLiteral("two")},
                       QVariantList{0, 1000, 4000, 5000, 9000}, QVariantList{}})
            .toList();

    QCOMPARE(lines.size(), 2);
    const QVariantMap first = lines.at(0).toMap();
    QCOMPARE(first.value(QStringLiteral("out")).toDouble(), 4.0);
    QCOMPARE(first.value(QStringLiteral("next")).toDouble(), 9.0);
    QCOMPARE(first.value(QStringLiteral("rest")).toDouble(), 5.0);
}

void TestSinging::takesALineWithoutWordTimesAsALine() {
    const QVariantMap line = call("lines", {QStringList{QStringLiteral("  two  words ")}, QVariantList{0}, QVariantList{}})
                                 .toList()
                                 .value(0)
                                 .toMap();

    QCOMPARE(line.value(QStringLiteral("timed")).toBool(), false);
    QCOMPARE(line.value(QStringLiteral("words")).toStringList(),
             (QStringList{QStringLiteral("two"), QStringLiteral("words")}));
}

void TestSinging::findsTheLineBeingSung() {
    const QStringList texts{QString{}, QStringLiteral("one"), QString{}, QStringLiteral("two")};
    const QVariantList times{0, 1000, 2000, 3000};

    QCOMPARE(call("currentOf", {texts, times, -1}).toInt(), -1);
    QCOMPARE(call("currentOf", {texts, times, 0}).toInt(), -1);
    QCOMPARE(call("currentOf", {texts, times, 1}).toInt(), 0);

    // Through the pause it is still the line before it.
    QCOMPARE(call("currentOf", {texts, times, 2}).toInt(), 0);
    QCOMPARE(call("currentOf", {texts, times, 3}).toInt(), 1);
}

void TestSinging::setsWordsInsideTheRoomGiven_data() {
    QTest::addColumn<QString>("text");
    QTest::addColumn<double>("width");
    QTest::addColumn<double>("height");
    QTest::addColumn<int>("rows");

    const QString line = QStringLiteral("wandering through electromagnetic avenues tonight singing everything");
    QTest::newRow("roomy") << line << 4000.0 << 400.0 << 3;
    QTest::newRow("narrow") << line << 200.0 << 400.0 << 3;
    QTest::newRow("low") << line << 900.0 << 30.0 << 3;
    QTest::newRow("one row") << line << 700.0 << 400.0 << 1;
    QTest::newRow("one word") << QStringLiteral("electromagnetic") << 90.0 << 400.0 << 3;
}

void TestSinging::setsWordsInsideTheRoomGiven() {
    QFETCH(QString, text);
    QFETCH(double, width);
    QFETCH(double, height);
    QFETCH(int, rows);

    const QVariantMap placed = call("placed", {text, QVariantMap{{QStringLiteral("size"), 60},
                                                                 {QStringLiteral("width"), width},
                                                                 {QStringLiteral("height"), height},
                                                                 {QStringLiteral("rows"), rows}}})
                                   .toMap();

    QVERIFY(placed.value(QStringLiteral("size")).toDouble() > 0);
    QVERIFY(placed.value(QStringLiteral("size")).toDouble() <= 60);
    QVERIFY(placed.value(QStringLiteral("rows")).toInt() <= rows);
    QVERIFY(placed.value(QStringLiteral("height")).toDouble() <= height + 0.01);

    const QVariantList words = placed.value(QStringLiteral("words")).toList();
    QCOMPARE(words.size(), text.split(QLatin1Char(' ')).size());
    for (const QVariant& one : words) {
        const QVariantMap word = one.toMap();
        const double half = word.value(QStringLiteral("w")).toDouble() / 2;
        QVERIFY(qAbs(word.value(QStringLiteral("x")).toDouble()) + half <= width / 2 + 0.01);
        QVERIFY(qAbs(word.value(QStringLiteral("y")).toDouble()) <= height / 2 + 0.01);
    }
}

// Not one full row and a word left over under it.
void TestSinging::setsRowsAboutAsLongAsEachOther() {
    const QVariantMap placed = call("placed", {QStringLiteral("aaaa bbbb cccc dddd eeee ffff"),
                                               QVariantMap{{QStringLiteral("size"), 10},
                                                           {QStringLiteral("width"), 250},
                                                           {QStringLiteral("rows"), 2}}})
                                   .toMap();

    QCOMPARE(placed.value(QStringLiteral("rows")).toInt(), 2);
    QCOMPARE(placed.value(QStringLiteral("width")).toDouble(), 140.0);
}

void TestSinging::setsWordsTheWayTheyAreRead_data() {
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("fromTheLeft");

    QTest::newRow("from the left") << QStringLiteral("one two three") << QStringLiteral("0 1 2");
    QTest::newRow("no letters") << QStringLiteral("1 2 3") << QStringLiteral("0 1 2");
    QTest::newRow("Turkish") << QString::fromUtf8("şu ığdır çayı") << QStringLiteral("0 1 2");
    QTest::newRow("Arabic") << QString::fromUtf8("قارب ورقي في") << QStringLiteral("2 1 0");
    QTest::newRow("Hebrew") << QString::fromUtf8("סירה של נייר") << QStringLiteral("2 1 0");
    QTest::newRow("English in Arabic") << QString::fromUtf8("قارب paper boat ورقي") << QStringLiteral("3 1 2 0");
    QTest::newRow("Arabic in English") << QString::fromUtf8("one قارب ورقي two") << QStringLiteral("0 2 1 3");
}

// The first word of a song in Arabic is the one on the right.
void TestSinging::setsWordsTheWayTheyAreRead() {
    QFETCH(QString, text);
    QFETCH(QString, fromTheLeft);

    const QVariantMap placed = call("placed", {text, QVariantMap{{QStringLiteral("size"), 10},
                                                                 {QStringLiteral("width"), 1000},
                                                                 {QStringLiteral("rows"), 1}}})
                                   .toMap();

    // Told in the order they are sung, whichever way they stand.
    std::map<double, QString> standing;
    const QVariantList words = placed.value(QStringLiteral("words")).toList();
    for (qsizetype i = 0; i < words.size(); ++i) {
        const QVariantMap word = words.at(i).toMap();
        QCOMPARE(word.value(QStringLiteral("t")).toString(), text.split(QLatin1Char(' ')).at(i));
        standing[word.value(QStringLiteral("x")).toDouble()] = QString::number(i);
    }
    QStringList seen;
    for (const auto& [x, i] : standing) {
        seen.append(i);
    }
    QCOMPARE(seen.join(QLatin1Char(' ')), fromTheLeft);
}

// Of a line's words, without the punctuation round them.
void TestSinging::findsTheLongestWord() {
    QCOMPARE(call("longestWord", {QStringLiteral("so (everything,) then...")}).toString(), QStringLiteral("everything"));
    QCOMPARE(call("longestWord", {QStringLiteral("oh ------------ don't")}).toString(), QStringLiteral("don't"));
    QCOMPARE(call("longestWord", {QString::fromUtf8("“yağmurlarda” 1999")}).toString(), QString::fromUtf8("yağmurlarda"));
    QCOMPARE(call("longestWord", {QStringLiteral("...")}).toString(), QString{});
    QCOMPARE(call("longestWord", {QString::fromUtf8("a 夜空")}).toString(), QString::fromUtf8("夜空"));
}

QTEST_GUILESS_MAIN(TestSinging)
#include "tst_singing.moc"
