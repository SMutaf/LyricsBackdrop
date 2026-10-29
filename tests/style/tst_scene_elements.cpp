#include "style/path_points.h"
#include "style/property_schema.h"
#include "style/reaction.h"
#include "style/style_document.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QTest>

#include <cmath>

using lw::style::formatPoints;
using lw::style::parsePoints;
using lw::style::Reaction;
using lw::style::ReactionCurve;
using lw::style::ReactionSource;
using lw::style::StyleDocument;
using lw::style::styleSchema;
using lw::style::wobbled;

namespace {

[[nodiscard]] QJsonObject jsonFrom(const QString& text) {
    return QJsonDocument::fromJson(text.toUtf8()).object();
}

[[nodiscard]] QJsonObject roundTrip(const StyleDocument& document) {
    return jsonFrom(QString::fromUtf8(QJsonDocument(document.toJson()).toJson()));
}

}  // namespace

// A scene: what it may hold, what each thing is called, and what the music
// is told to do to it.
class TestSceneElements : public QObject {
    Q_OBJECT

private slots:
    void offersEveryKindOfElement_data();
    void offersEveryKindOfElement();
    void givesEveryDrawnElementTheSameCommonProperties();

    void addsAnElementOnTopOfTheRest();
    void namesASecondElementOfAKindApart();
    void refusesAKindNobodyDeclared();
    void refusesASecondBackground();

    void takesAnElementAway();
    void keepsTheWordsWhateverIsAsked();
    void movesAnElementUpAndDownTheOrder();

    void callsAnElementAfterItsKindUntilItIsRenamed();

    void keepsReactionsWithTheElementTheyMove();
    void takesReactionsAwayWithTheElement();
    void writesAReactionOutAndReadsItBack();
    void writesNoBandUnlessTheSourceIsOne();
    void readsAReactionThatNamesSomethingUnknown();
    void keepsAnOldThemeThatHasNoReactions();
    void saysNothingFollowsTheMusicInAStillScene();
    void saysAReactionFollowsTheMusic();
    void saysStringsFollowTheMusicOnTheirOwn();
    void saysStringsNobodyHasOnFollowNothing();
    void saysARecordMovesWithThePlayingRatherThanWithTheSound();

    void writesAPathAsSomethingLegible();
    void readsBackWhatItWrote();
    void skipsThePartsOfAPathItCannotRead();

    void runsAWaveAlongAPath();
    void keepsTheEndsOfAnOpenPathWhereTheyWere();
    void movesTheEndsOfAClosedPathToo();
    void leavesAPathAloneWithNothingToWobble();
    void movesAcrossTheLineRatherThanAlongIt();
};

void TestSceneElements::offersEveryKindOfElement_data() {
    QTest::addColumn<QString>("type");

    QTest::newRow("circle") << QString::fromUtf8(lw::style::kCircleType);
    QTest::newRow("ring") << QString::fromUtf8(lw::style::kRingType);
    QTest::newRow("rectangle") << QString::fromUtf8(lw::style::kRectangleType);
    QTest::newRow("path") << QString::fromUtf8(lw::style::kPathType);
    QTest::newRow("image") << QString::fromUtf8(lw::style::kImageType);
    QTest::newRow("strings") << QString::fromUtf8(lw::style::kStringsType);
    QTest::newRow("record") << QString::fromUtf8(lw::style::kRecordType);
    QTest::newRow("lyrics") << QString::fromUtf8(lw::style::kLyricsLayerId);
    QTest::newRow("background") << QString::fromUtf8(lw::style::kBackgroundLayerId);
}

void TestSceneElements::offersEveryKindOfElement() {
    QFETCH(QString, type);

    // The registry is the only place that knows what kinds exist, which is
    // what lets a new one be an entry there and nothing else.
    const lw::style::LayerSchema* schema = styleSchema().layer(type);
    QVERIFY(schema != nullptr);
    QVERIFY(!schema->label.isEmpty());
    QVERIFY(!schema->properties.isEmpty());
}

void TestSceneElements::givesEveryDrawnElementTheSameCommonProperties() {
    static const QStringList common = {
        QStringLiteral("x"),
        QStringLiteral("y"),
        QStringLiteral("rotation"),
        QStringLiteral("color"),
        QStringLiteral("opacity"),
        QStringLiteral("blendMode"),
        QStringLiteral("glow"),
    };

    static const QStringList drawn = {
        QString::fromUtf8(lw::style::kCircleType),
        QString::fromUtf8(lw::style::kRingType),
        QString::fromUtf8(lw::style::kRectangleType),
        QString::fromUtf8(lw::style::kPathType),
        QString::fromUtf8(lw::style::kImageType),
    };

    // Where they make sense they are the same named properties, so a
    // reaction written for one shape means the same thing on another.
    for (const QString& type : drawn) {
        const lw::style::LayerSchema* schema = styleSchema().layer(type);
        QVERIFY(schema != nullptr);

        for (const QString& key : common) {
            QVERIFY2(schema->property(key) != nullptr, qPrintable(type + QLatin1Char('.') + key));
        }
    }
}

void TestSceneElements::addsAnElementOnTopOfTheRest() {
    StyleDocument scene = StyleDocument::defaults();

    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    QCOMPARE(id, QStringLiteral("circle"));
    QCOMPARE(scene.layerIds().last(), id);
    QCOMPARE(scene.layers().size(), 3);
}

void TestSceneElements::namesASecondElementOfAKindApart() {
    StyleDocument scene = StyleDocument::defaults();

    const QString first = scene.addElement(QString::fromUtf8(lw::style::kRingType));
    const QString second = scene.addElement(QString::fromUtf8(lw::style::kRingType));
    const QString third = scene.addElement(QString::fromUtf8(lw::style::kRingType));

    QCOMPARE(first, QStringLiteral("ring"));
    QCOMPARE(second, QStringLiteral("ring-2"));
    QCOMPARE(third, QStringLiteral("ring-3"));
}

void TestSceneElements::refusesAKindNobodyDeclared() {
    StyleDocument scene = StyleDocument::defaults();

    QVERIFY(scene.addElement(QStringLiteral("hexagon")).isEmpty());
    QCOMPARE(scene.layers().size(), 2);
}

void TestSceneElements::refusesASecondBackground() {
    StyleDocument scene = StyleDocument::defaults();

    // There is one backdrop and one set of words, and they are already here.
    QVERIFY(scene.addElement(QString::fromUtf8(lw::style::kBackgroundLayerId)).isEmpty());
    QVERIFY(scene.addElement(QString::fromUtf8(lw::style::kLyricsLayerId)).isEmpty());
}

void TestSceneElements::takesAnElementAway() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    QVERIFY(scene.removeElement(id));
    QVERIFY(!scene.hasLayer(id));
    QVERIFY(!scene.removeElement(id));
}

void TestSceneElements::keepsTheWordsWhateverIsAsked() {
    StyleDocument scene = StyleDocument::defaults();

    // The words are what this application is for: a scene without them is
    // a wallpaper.
    QVERIFY(!scene.removeElement(QString::fromUtf8(lw::style::kLyricsLayerId)));
    QVERIFY(scene.hasLayer(QString::fromUtf8(lw::style::kLyricsLayerId)));
}

void TestSceneElements::movesAnElementUpAndDownTheOrder() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    QVERIFY(scene.moveElement(id, 0));
    QCOMPARE(scene.layerIds().first(), id);

    QVERIFY(scene.moveElement(id, 99));
    QCOMPARE(scene.layerIds().last(), id);

    // Already where it was asked to go.
    QVERIFY(!scene.moveElement(id, 99));
}

void TestSceneElements::callsAnElementAfterItsKindUntilItIsRenamed() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kRectangleType));

    QCOMPARE(scene.elementName(id), QStringLiteral("Rectangle"));

    QVERIFY(scene.setElementName(id, QStringLiteral("Left speaker")));
    QCOMPARE(scene.elementName(id), QStringLiteral("Left speaker"));
}

void TestSceneElements::keepsReactionsWithTheElementTheyMove() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    Reaction reaction;
    reaction.property = QStringLiteral("radius");
    reaction.amount = 0.1;

    QVERIFY(scene.addReaction(id, reaction));
    QCOMPARE(scene.reactions(id).size(), 1);

    QVERIFY(scene.removeReaction(id, 0));
    QVERIFY(scene.reactions(id).isEmpty());
    QVERIFY(!scene.removeReaction(id, 0));
}

void TestSceneElements::takesReactionsAwayWithTheElement() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    Reaction reaction;
    reaction.property = QStringLiteral("radius");
    QVERIFY(scene.addReaction(id, reaction));
    QVERIFY(scene.removeElement(id));

    // A reaction belongs to the thing it moves, so there is nothing left of
    // it to go wrong later.
    QVERIFY(scene.reactions(id).isEmpty());
}

void TestSceneElements::writesAReactionOutAndReadsItBack() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    Reaction reaction;
    reaction.property = QStringLiteral("radius");
    reaction.source = ReactionSource::Bin;
    reaction.bin = 7;
    reaction.amount = -0.25;
    reaction.attackMs = 15;
    reaction.releaseMs = 900;
    reaction.curve = ReactionCurve::Linear;
    QVERIFY(scene.addReaction(id, reaction));

    const StyleDocument read = StyleDocument::fromJson(roundTrip(scene));

    QCOMPARE(read.reactions(id).size(), 1);
    QVERIFY(read.reactions(id).first() == reaction);
}

void TestSceneElements::writesNoBandUnlessTheSourceIsOne() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    Reaction reaction;
    reaction.property = QStringLiteral("radius");
    reaction.source = ReactionSource::Bass;
    reaction.bin = 7;
    QVERIFY(scene.addReaction(id, reaction));

    const QString written = QString::fromUtf8(QJsonDocument(scene.toJson()).toJson());

    // A theme file should not be full of bands nobody chose.
    QVERIFY(!written.contains(QStringLiteral("\"bin\"")));
}

void TestSceneElements::readsAReactionThatNamesSomethingUnknown() {
    QStringList problems;
    const StyleDocument scene = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "layers": [
            {"id": "circle", "type": "circle", "properties": {},
             "reactions": [{"property": "radius", "source": "sparkle", "amount": 0.2}]}
        ]
    })"),
                                                        &problems);

    // Kept and said out loud: the file may have been written by a later
    // version, and throwing it away would lose somebody's work.
    QCOMPARE(scene.reactions(QStringLiteral("circle")).size(), 1);
    QVERIFY(scene.reactions(QStringLiteral("circle")).first().source == ReactionSource::Bass);
    QVERIFY(!problems.isEmpty());
}

void TestSceneElements::keepsAnOldThemeThatHasNoReactions() {
    QStringList problems;
    const StyleDocument scene = StyleDocument::fromJson(jsonFrom(R"({
        "schemaVersion": 1,
        "name": "Sidebar",
        "layers": [
            {"id": "background", "type": "background", "properties": {"dimOpacity": 0.5}},
            {"id": "lyrics", "type": "lyrics", "properties": {"anchor": "left"}}
        ]
    })"),
                                                        &problems);

    // Every theme written before any of this existed still loads, with
    // nothing to say about it.
    QCOMPARE(scene.name(), QStringLiteral("Sidebar"));
    QCOMPARE(scene.layers().size(), 2);
    QCOMPARE(scene.value(QStringLiteral("lyrics"), QStringLiteral("anchor")).toString(),
             QStringLiteral("left"));
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join(QStringLiteral("; "))));
}

void TestSceneElements::saysNothingFollowsTheMusicInAStillScene() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kCircleType)).isEmpty());

    // The question the application asks before it opens an audio device.
    QVERIFY(!scene.followsTheMusic());
}

void TestSceneElements::saysAReactionFollowsTheMusic() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kCircleType));

    Reaction reaction;
    reaction.property = QStringLiteral("radius");
    reaction.source = ReactionSource::Bass;
    reaction.amount = 0.2;
    QVERIFY(scene.addReaction(id, reaction));

    QVERIFY(scene.followsTheMusic());
}

void TestSceneElements::saysStringsFollowTheMusicOnTheirOwn() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kStringsType)).isEmpty());

    // A set of strings is plucked by what it hears rather than by a
    // binding, so it is music that is being followed with nothing bound to
    // anything.
    QVERIFY(!scene.hasAnyReaction());
    QVERIFY(scene.followsTheMusic());
}

void TestSceneElements::saysStringsNobodyHasOnFollowNothing() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kStringsType));
    QVERIFY(scene.setLayerEnabled(id, false));

    // Switched off is switched off: nothing is drawn, so nothing has to be
    // listened to.
    QVERIFY(!scene.followsTheMusic());
}

void TestSceneElements::saysARecordMovesWithThePlayingRatherThanWithTheSound() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kRecordType));
    QVERIFY(!id.isEmpty());

    // A record turns while a song is playing, whatever is coming out of the
    // speakers, so it is not a reason to open an audio device.
    QVERIFY(scene.movesWithPlayback());
    QVERIFY(!scene.followsTheMusic());

    QVERIFY(scene.setLayerEnabled(id, false));
    QVERIFY(!scene.movesWithPlayback());

    QVERIFY(!StyleDocument::defaults().movesWithPlayback());
}

void TestSceneElements::writesAPathAsSomethingLegible() {
    const QString written = formatPoints({QPointF(0.1, 0.5), QPointF(0.42, 0.33)});

    QCOMPARE(written, QStringLiteral("0.1000,0.5000 0.4200,0.3300"));
}

void TestSceneElements::readsBackWhatItWrote() {
    const QList<QPointF> points = {QPointF(0.1, 0.5), QPointF(0.42, 0.33), QPointF(0.9, 0.1)};
    const QList<QPointF> read = parsePoints(formatPoints(points));

    QCOMPARE(read.size(), points.size());
    for (int index = 0; index < points.size(); ++index) {
        QVERIFY(qFuzzyCompare(read.at(index).x(), points.at(index).x()));
        QVERIFY(qFuzzyCompare(read.at(index).y(), points.at(index).y()));
    }
}

void TestSceneElements::skipsThePartsOfAPathItCannotRead() {
    // Half a path is still a path: a theme somebody typed by hand should
    // not disappear over a stray comma.
    const QList<QPointF> read = parsePoints(QStringLiteral("0.1,0.5 nonsense 0.3 0.7,0.2"));

    QCOMPARE(read.size(), 2);
    QVERIFY(qFuzzyCompare(read.first().x(), 0.1));
    QVERIFY(qFuzzyCompare(read.last().y(), 0.2));
}

namespace {

// A straight line across the middle of the screen, which is what the three
// wave lines preset is made of.
[[nodiscard]] QList<QPointF> straightLine(int points = 9) {
    QList<QPointF> line;
    for (int index = 0; index < points; ++index) {
        line.append(QPointF(static_cast<double>(index) / (points - 1), 0.5));
    }
    return line;
}

}  // namespace

void TestSceneElements::runsAWaveAlongAPath() {
    const QList<QPointF> line = straightLine();
    const QList<QPointF> moved = wobbled(line, 0.1, 1.0, 0.0, false);

    QCOMPARE(moved.size(), line.size());

    // Something in the middle has moved, and the line is still a line of
    // the same length.
    bool anyMoved = false;
    for (int index = 0; index < line.size(); ++index) {
        if (std::abs(moved.at(index).y() - line.at(index).y()) > 1e-6) {
            anyMoved = true;
        }
    }

    QVERIFY(anyMoved);
}

void TestSceneElements::keepsTheEndsOfAnOpenPathWhereTheyWere() {
    const QList<QPointF> line = straightLine();

    for (const qreal phase : {0.0, 0.25, 0.5, 0.75}) {
        const QList<QPointF> moved = wobbled(line, 0.4, 3.0, phase, false);

        // A line drawn from one side of the screen to the other stays
        // attached to both sides, however hard the music pushes it.
        QVERIFY(qFuzzyCompare(moved.first().x(), line.first().x()));
        QVERIFY(qFuzzyCompare(moved.first().y(), line.first().y()));
        QVERIFY(qFuzzyCompare(moved.last().x(), line.last().x()));
        QVERIFY(qFuzzyCompare(moved.last().y(), line.last().y()));
    }
}

void TestSceneElements::movesTheEndsOfAClosedPathToo() {
    QList<QPointF> ring;
    for (int index = 0; index < 8; ++index) {
        const double angle = index * 2.0 * 3.14159265358979 / 8.0;
        ring.append(QPointF(0.5 + 0.2 * std::cos(angle), 0.5 + 0.2 * std::sin(angle)));
    }

    // A quarter of the way through the wave, where it is at its fullest at
    // the start of the path rather than crossing zero there.
    const QList<QPointF> moved = wobbled(ring, 0.1, 2.0, 0.25, true);

    // A closed path has no ends to pin, so its first point is pushed like
    // any other.
    const bool firstMoved = std::abs(moved.first().x() - ring.first().x()) > 1e-6 ||
                            std::abs(moved.first().y() - ring.first().y()) > 1e-6;
    QVERIFY(firstMoved);
}

void TestSceneElements::leavesAPathAloneWithNothingToWobble() {
    const QList<QPointF> line = straightLine();

    QCOMPARE(wobbled(line, 0.0, 3.0, 0.5, false), line);
    QCOMPARE(wobbled({QPointF(0.1, 0.1)}, 0.5, 3.0, 0.5, false).size(), 1);
}

void TestSceneElements::movesAcrossTheLineRatherThanAlongIt() {
    const QList<QPointF> line = straightLine();
    const QList<QPointF> moved = wobbled(line, 0.2, 1.0, 0.25, false);

    // The line runs across the screen, so the wave has to move its points
    // up and down and never sideways.
    for (int index = 0; index < line.size(); ++index) {
        QVERIFY2(qFuzzyCompare(moved.at(index).x(), line.at(index).x()),
                 qPrintable(QString::number(moved.at(index).x())));
    }
}

QTEST_APPLESS_MAIN(TestSceneElements)

#include "tst_scene_elements.moc"
