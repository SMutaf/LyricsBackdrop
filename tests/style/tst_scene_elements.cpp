#include "style/property_schema.h"
#include "style/reaction.h"
#include "style/style_document.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>

using lw::style::Reaction;
using lw::style::ReactionCurve;
using lw::style::ReactionSource;
using lw::style::StyleDocument;
using lw::style::styleSchema;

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
    void saysBarsFollowTheMusicOnTheirOwn();
    void saysBarsNobodyHasOnFollowNothing();
};

void TestSceneElements::offersEveryKindOfElement_data() {
    QTest::addColumn<QString>("type");

    QTest::newRow("spectrum") << QString::fromUtf8(lw::style::kSpectrumType);
    QTest::newRow("spectrum device") << QString::fromUtf8(lw::style::kSpectrumDeviceType);
    QTest::newRow("ink") << QString::fromUtf8(lw::style::kInkType);
    QTest::newRow("pixel heart") << QString::fromUtf8(lw::style::kPixelHeartType);
    QTest::newRow("fish") << QString::fromUtf8(lw::style::kFishType);
    QTest::newRow("shadertoy") << QString::fromUtf8(lw::style::kShadertoyType);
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
        QStringLiteral("opacity"),
    };

    static const QStringList drawn = {
        QString::fromUtf8(lw::style::kSpectrumType),
        QString::fromUtf8(lw::style::kSpectrumDeviceType),
        QString::fromUtf8(lw::style::kInkType),
        QString::fromUtf8(lw::style::kPixelHeartType),
        QString::fromUtf8(lw::style::kFishType),
        QString::fromUtf8(lw::style::kShadertoyType),
    };

    // Where they make sense they are the same named properties, so a
    // reaction written for one thing means the same on another.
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

    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

    QCOMPARE(id, QStringLiteral("pixelHeart"));
    QCOMPARE(scene.layerIds().last(), id);
    QCOMPARE(scene.layers().size(), 3);
}

void TestSceneElements::namesASecondElementOfAKindApart() {
    StyleDocument scene = StyleDocument::defaults();

    const QString first = scene.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    const QString second = scene.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    const QString third = scene.addElement(QString::fromUtf8(lw::style::kSpectrumType));

    QCOMPARE(first, QStringLiteral("spectrum"));
    QCOMPARE(second, QStringLiteral("spectrum-2"));
    QCOMPARE(third, QStringLiteral("spectrum-3"));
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
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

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
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

    QVERIFY(scene.moveElement(id, 0));
    QCOMPARE(scene.layerIds().first(), id);

    QVERIFY(scene.moveElement(id, 99));
    QCOMPARE(scene.layerIds().last(), id);

    // Already where it was asked to go.
    QVERIFY(!scene.moveElement(id, 99));
}

void TestSceneElements::callsAnElementAfterItsKindUntilItIsRenamed() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

    QCOMPARE(scene.elementName(id), QStringLiteral("Pixel heart"));

    QVERIFY(scene.setElementName(id, QStringLiteral("My heart")));
    QCOMPARE(scene.elementName(id), QStringLiteral("My heart"));
}

void TestSceneElements::keepsReactionsWithTheElementTheyMove() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

    Reaction reaction;
    reaction.property = QStringLiteral("size");
    reaction.amount = 0.1;

    QVERIFY(scene.addReaction(id, reaction));
    QCOMPARE(scene.reactions(id).size(), 1);

    QVERIFY(scene.removeReaction(id, 0));
    QVERIFY(scene.reactions(id).isEmpty());
    QVERIFY(!scene.removeReaction(id, 0));
}

void TestSceneElements::takesReactionsAwayWithTheElement() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

    Reaction reaction;
    reaction.property = QStringLiteral("size");
    QVERIFY(scene.addReaction(id, reaction));
    QVERIFY(scene.removeElement(id));

    // A reaction belongs to the thing it moves, so there is nothing left of
    // it to go wrong later.
    QVERIFY(scene.reactions(id).isEmpty());
}

void TestSceneElements::writesAReactionOutAndReadsItBack() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

    Reaction reaction;
    reaction.property = QStringLiteral("size");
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
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kPixelHeartType));

    Reaction reaction;
    reaction.property = QStringLiteral("size");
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
            {"id": "pixelHeart", "type": "pixelHeart", "properties": {},
             "reactions": [{"property": "size", "source": "sparkle", "amount": 0.2}]}
        ]
    })"),
                                                        &problems);

    // Kept and said out loud: the file may have been written by a later
    // version, and throwing it away would lose somebody's work.
    QCOMPARE(scene.reactions(QStringLiteral("pixelHeart")).size(), 1);
    QVERIFY(scene.reactions(QStringLiteral("pixelHeart")).first().source == ReactionSource::Bass);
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
    // The question the application asks before it opens an audio device: no
    // for the words alone.
    QVERIFY(!StyleDocument::defaults().followsTheMusic());
}

void TestSceneElements::saysAReactionFollowsTheMusic() {
    StyleDocument scene = StyleDocument::defaults();
    Reaction reaction;
    reaction.property = QStringLiteral("fontSizePx");
    reaction.source = ReactionSource::Bass;
    reaction.amount = 6.0;
    QVERIFY(scene.addReaction(QString::fromUtf8(lw::style::kLyricsLayerId), reaction));

    QVERIFY(scene.followsTheMusic());
}

void TestSceneElements::saysBarsFollowTheMusicOnTheirOwn() {
    StyleDocument scene = StyleDocument::defaults();
    QVERIFY(!scene.addElement(QString::fromUtf8(lw::style::kSpectrumType)).isEmpty());

    // A row of bars is moved by what it hears rather than by a binding, so
    // it is music that is being followed with nothing bound to anything.
    QVERIFY(!scene.hasAnyReaction());
    QVERIFY(scene.followsTheMusic());
}

void TestSceneElements::saysBarsNobodyHasOnFollowNothing() {
    StyleDocument scene = StyleDocument::defaults();
    const QString id = scene.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    QVERIFY(scene.setLayerEnabled(id, false));

    // Switched off is switched off: nothing is drawn, so nothing has to be
    // listened to.
    QVERIFY(!scene.followsTheMusic());
}

QTEST_APPLESS_MAIN(TestSceneElements)

#include "tst_scene_elements.moc"
