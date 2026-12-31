#include "style/property_schema.h"

#include <QColor>
#include <QFile>
#include <QObject>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariant>
#include <QVariantMap>

using lw::style::kBackgroundLayerId;
using lw::style::kLyricsLayerId;
using lw::style::LayerSchema;
using lw::style::PropertySpec;
using lw::style::PropertyType;
using lw::style::styleSchema;

namespace {

[[nodiscard]] PropertySpec numberFrom(int minimum, int maximum, PropertyType type) {
    PropertySpec spec;
    spec.key = QStringLiteral("number");
    spec.type = type;
    spec.minimum = minimum;
    spec.maximum = maximum;
    spec.defaultValue = minimum;
    return spec;
}

}  // namespace

class TestPropertySchema : public QObject {
    Q_OBJECT

private slots:
    // The schema is what the editor's controls, the document's defaults and
    // the document's validation are all derived from, so a property described
    // badly here is wrong in three places at once.
    void everyPropertySaysWhatItIsCalledAndWhereItBelongs();
    void everyPropertyBelongsToAGroupTheSchemaDeclares();
    void offersAShaderOnlyTheSettingsItAnswers();
    void offersNoSettingAnotherChoiceLeavesIdle();
    void letsOnlyAStyleThatFollowsTheWordsBeTold();
    void offersACardWhatItsOwnLayoutReads();
    void offersTheCinemaCardItsTwoLooks();
    void offersTheCapsuleCardItsTwoLooks();
    void offersTheThinShadowWhereThereIsAShadow();
    void offersTheShadeOfTheThreadsAlone();
    void keepsTheCardsOwnLayoutOutOfTheLyricStyles();
    void keepsHowALineChangesOffTheForm();
    void everyKeyIsUniqueWithinItsLayer();
    void everyNumberHasARangeItsDefaultFitsIn();
    void everyChoiceDefaultsToOneOfItsOwnOptions();
    void everyColourDefaultsToAColourThatCanBeRead();
    void theDefaultsCoverEveryPropertyOfTheLayer();

    void offersTheTwoLayersTheViewDraws();
    void findsNoLayerItWasNotGiven();
    void findsNoPropertyTheLayerDoesNotHave();

    void keepsANumberInsideItsRange_data();
    void keepsANumberInsideItsRange();
    void roundsARealOntoAWholeNumber();
    void readsAColourWrittenAsText();
    void refusesAColourThatIsNotOne();
    void refusesAChoiceNobodyDeclared();
    void refusesAValueOfTheWrongType_data();
    void refusesAValueOfTheWrongType();
};

void TestPropertySchema::everyPropertySaysWhatItIsCalledAndWhereItBelongs() {
    for (const LayerSchema& layer : styleSchema().layers()) {
        QVERIFY2(!layer.type.isEmpty(), "a layer with no type cannot be looked up");
        QVERIFY2(!layer.label.isEmpty(), qPrintable(layer.type));

        for (const PropertySpec& spec : layer.properties) {
            QVERIFY2(!spec.key.isEmpty(), qPrintable(layer.type));

            // The editor shows the label beside the control it builds, so a
            // property with no label would appear as a nameless slider.
            QVERIFY2(!spec.label.isEmpty(), qPrintable(layer.type + QLatin1Char('.') + spec.key));
            QVERIFY2(spec.defaultValue.isValid(),
                     qPrintable(layer.type + QLatin1Char('.') + spec.key));
        }
    }
}

void TestPropertySchema::everyPropertyBelongsToAGroupTheSchemaDeclares() {
    for (const LayerSchema& layer : styleSchema().layers()) {
        for (const PropertySpec& spec : layer.properties) {
            // In no group at all is a property the editor never offers,
            // which a theme sets for itself: a shader's features.
            if (spec.group.isEmpty()) {
                QCOMPARE(spec.key, QStringLiteral("features"));
                continue;
            }

            // A group the schema does not declare has no label, so the editor
            // would have a category it cannot name.
            QVERIFY2(!styleSchema().groupLabel(spec.group).isEmpty(),
                     qPrintable(layer.type + QLatin1Char('.') + spec.key +
                                QStringLiteral(" is in \"") + spec.group +
                                QStringLiteral("\", which is not a group")));
        }
    }
}

void TestPropertySchema::offersNoSettingAnotherChoiceLeavesIdle() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);
    const auto offered = [lyrics](const char* key, const QVariantMap& changes) {
        QVariantMap values = lyrics->defaults();
        values.insert(changes);
        return lyrics->property(QString::fromLatin1(key))->appliesTo(values);
    };
    const QVariantMap noEdge{{QStringLiteral("textEffect"), QStringLiteral("none")}};
    const QVariantMap outline{{QStringLiteral("textEffect"), QStringLiteral("outline")}};
    const QVariantMap fromAlbum{{QStringLiteral("useAlbumArtColor"), true}};

    QVERIFY(offered("shadowOffsetPx", {}));
    QVERIFY(!offered("shadowColor", noEdge));
    QVERIFY(!offered("shadowOffsetPx", noEdge));
    QVERIFY(offered("shadowColor", outline));
    QVERIFY(!offered("shadowOffsetPx", outline));
    // The stack's cards are printed in it, edge or no edge.
    QVERIFY(offered("shadowColor", {{QStringLiteral("lyricStyle"), QStringLiteral("stack")},
                                    {QStringLiteral("textEffect"), QStringLiteral("none")}}));
    QVERIFY(offered("activeColor", {}));
    QVERIFY(!offered("activeColor", fromAlbum));

    // A backdrop that is not dimmed has no colour, padding or softness.
    const LayerSchema* ground = styleSchema().layer(QString::fromUtf8(kBackgroundLayerId));
    QVariantMap dim = ground->defaults();
    for (const char* key : {"dimColor", "dimPadPx", "dimFeather"}) {
        QVERIFY2(!ground->property(QString::fromLatin1(key))->appliesTo(dim), key);
    }
    dim.insert(QStringLiteral("dimOpacity"), 0.4);
    for (const char* key : {"dimColor", "dimPadPx", "dimFeather"}) {
        QVERIFY2(ground->property(QString::fromLatin1(key))->appliesTo(dim), key);
    }
}

void TestPropertySchema::letsOnlyAStyleThatFollowsTheWordsBeTold() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);
    const PropertySpec* byWord = lyrics->property(QStringLiteral("wordByWord"));
    QVERIFY(byWord != nullptr);
    QCOMPARE(byWord->defaultValue, QVariant(true));

    for (const QString& style : lyrics->property(QStringLiteral("lyricStyle"))->options) {
        QVariantMap values = lyrics->defaults();
        values.insert(QStringLiteral("lyricStyle"), style);
        QVERIFY2(byWord->appliesTo(values) == lw::style::lyricStyleFollowsWords(style), qPrintable(style));

        // A card has its own way of showing the words.
        values.insert(QStringLiteral("cardStyle"), QStringLiteral("vinyl"));
        QVERIFY2(!byWord->appliesTo(values), qPrintable(style));
    }
}

void TestPropertySchema::keepsHowALineChangesOffTheForm() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);

    // Still in a style, so a theme can say it; only no row of its own.
    for (const char* key : {"transition", "easing"}) {
        const PropertySpec* spec = lyrics->property(QString::fromLatin1(key));
        QVERIFY2(spec != nullptr, key);
        QCOMPARE(spec->controlFor(lyrics->defaults()), QStringLiteral("canvas"));
    }

    // How long it takes is a row, for every style and every card there is.
    const PropertySpec* duration = lyrics->property(QStringLiteral("durationMs"));
    QVERIFY(duration != nullptr);
    QVERIFY(duration->controlFor(lyrics->defaults()) != QStringLiteral("canvas"));
    for (const char* key : {"lyricStyle", "cardStyle"}) {
        for (const QString& option : lyrics->property(QString::fromLatin1(key))->options) {
            if (option == QStringLiteral("none")) {
                continue;
            }
            QVariantMap values = lyrics->defaults();
            values.insert(QString::fromLatin1(key), option);
            QVERIFY2(duration->appliesTo(values), qPrintable(option));
        }
    }
}

void TestPropertySchema::offersACardWhatItsOwnLayoutReads() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);

    // The cards' layouts are said in card_specs.js, which the view draws
    // from; the schema's own list of them has to agree.
    QFile file(QStringLiteral(LW_CARD_SPECS));
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString specs = QString::fromUtf8(file.readAll());

    for (const QString& card : lyrics->property(QStringLiteral("cardStyle"))->options) {
        // The psychedelic poster has room for the line being sung and no other,
        // and three more cards write the others themselves.
        static const QStringList own{QStringLiteral("none"), QStringLiteral("psych"),
                                     QStringLiteral("newspaper"), QStringLiteral("jukebox"),
                                     QStringLiteral("terminal")};
        if (own.contains(card)) {
            continue;
        }
        const QRegularExpression entry(QStringLiteral("\\n    %1:\\s*\\{.*?layout: \"(\\w+)\"").arg(card),
                                       QRegularExpression::DotMatchesEverythingOption);
        const QString layout = entry.match(specs).captured(1);
        QVERIFY2(!layout.isEmpty(), qPrintable(card));

        QVariantMap carded = lyrics->defaults();
        carded.insert(QStringLiteral("cardStyle"), card);
        QVariantMap bare = lyrics->defaults();
        bare.insert(QStringLiteral("lyricStyle"), layout);
        const PropertySpec* others = lyrics->property(QStringLiteral("inactiveOpacity"));
        QVERIFY2(others->appliesTo(carded) == others->appliesTo(bare), qPrintable(card));
    }

    // The lamps stand out from the wallpaper only where that is behind them.
    const PropertySpec* contrast = lyrics->property(QStringLiteral("cardLedContrast"));
    QVERIFY(contrast != nullptr);
    QVariantMap board = lyrics->defaults();
    board.insert(QStringLiteral("cardStyle"), QStringLiteral("led"));
    QVERIFY(!contrast->appliesTo(board));
    board.insert(QStringLiteral("cardBare"), true);
    QVERIFY(contrast->appliesTo(board));
    board.insert(QStringLiteral("cardStyle"), QStringLiteral("marquee"));
    QVERIFY(!contrast->appliesTo(board));
}

void TestPropertySchema::offersTheCinemaCardItsTwoLooks() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);

    // The look the card has always had, unless the other is asked for: a
    // saved cinema card must not change by itself.
    const PropertySpec* look = lyrics->property(QStringLiteral("cardCinemaLook"));
    QVERIFY(look != nullptr);
    QCOMPARE(look->defaultValue.toString(), QStringLiteral("classic"));
    QCOMPARE(look->options, QStringList({QStringLiteral("classic"), QStringLiteral("wide")}));

    for (const QString& card : lyrics->property(QStringLiteral("cardStyle"))->options) {
        QVariantMap values = lyrics->defaults();
        values.insert(QStringLiteral("cardStyle"), card);
        QVERIFY2(look->appliesTo(values) == (card == QStringLiteral("cinema")), qPrintable(card));
    }
}

void TestPropertySchema::offersTheCapsuleCardItsTwoLooks() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);

    const PropertySpec* look = lyrics->property(QStringLiteral("cardCapsuleLook"));
    const PropertySpec* blend = lyrics->property(QStringLiteral("cardBlend"));
    QVERIFY(look != nullptr && blend != nullptr);
    QCOMPARE(look->options, QStringList({QStringLiteral("classic"), QStringLiteral("glass")}));
    QCOMPARE(look->defaultValue.toString(), QStringLiteral("classic"));

    for (const QString& card : lyrics->property(QStringLiteral("cardStyle"))->options) {
        QVariantMap values = lyrics->defaults();
        values.insert(QStringLiteral("cardStyle"), card);
        QVERIFY2(look->appliesTo(values) == (card == QStringLiteral("capsule")), qPrintable(card));
    }

    // Glass shows what is behind it already, so only the plain pill is
    // offered blending with the desktop.
    QVariantMap values = lyrics->defaults();
    values.insert(QStringLiteral("cardStyle"), QStringLiteral("capsule"));
    values.insert(QStringLiteral("cardCapsuleLook"), QStringLiteral("glass"));
    QVERIFY(!blend->appliesTo(values));
    values.insert(QStringLiteral("cardCapsuleLook"), QStringLiteral("classic"));
    QVERIFY(blend->appliesTo(values));

    // And the look of a capsule not in use changes nothing for another card.
    values.insert(QStringLiteral("cardStyle"), QStringLiteral("glass"));
    QVERIFY(!blend->appliesTo(values));
    values.insert(QStringLiteral("cardStyle"), QStringLiteral("polaroid"));
    QVERIFY(blend->appliesTo(values));
}

// Only a card that throws a card's shadow is offered the thin one, and the
// deeper one is what it comes with.
void TestPropertySchema::offersTheThinShadowWhereThereIsAShadow() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);
    const PropertySpec* thin = lyrics->property(QStringLiteral("cardThinShadow"));
    QVERIFY(thin != nullptr);
    QCOMPARE(thin->defaultValue.toBool(), false);

    const QStringList without = {QStringLiteral("none"), QStringLiteral("brutal"), QStringLiteral("float"),
                                 QStringLiteral("seven"), QStringLiteral("fold")};
    for (const QString& card : lyrics->property(QStringLiteral("cardStyle"))->options) {
        QVariantMap values = lyrics->defaults();
        values.insert(QStringLiteral("cardStyle"), card);
        QVERIFY2(thin->appliesTo(values) == !without.contains(card), qPrintable(card));

        // A board without its board has only lamps; no other card is one.
        values.insert(QStringLiteral("cardBare"), true);
        QVERIFY2(thin->appliesTo(values) == (!without.contains(card) && card != QStringLiteral("led")),
                 qPrintable(card));
    }
}

// Of the orb's looks only the ball of threads has a dark behind it.
void TestPropertySchema::offersTheShadeOfTheThreadsAlone() {
    const LayerSchema* toy = styleSchema().layer(QStringLiteral("shadertoy"));
    QVERIFY(toy != nullptr);
    const PropertySpec* shade = toy->property(QStringLiteral("shade"));
    QVERIFY(shade != nullptr);
    QCOMPARE(shade->defaultValue.toBool(), true);

    for (const QString& look : toy->property(QStringLiteral("look"))->options) {
        QVariantMap values = toy->defaults();
        values.insert(QStringLiteral("look"), look);
        QVERIFY(!shade->appliesTo(values));
        values.insert(QStringLiteral("features"), QStringLiteral("orb,speed,box"));
        QVERIFY2(shade->appliesTo(values) == (look == QStringLiteral("threads")), qPrintable(look));
    }
}

void TestPropertySchema::keepsTheCardsOwnLayoutOutOfTheLyricStyles() {
    const LayerSchema* lyrics = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(lyrics != nullptr);

    // Some cards set the line being sung large with the others small beside
    // it. That is the card's, and not a style for words on the wallpaper.
    QVERIFY(!lyrics->property(QStringLiteral("lyricStyle"))->options.contains(QStringLiteral("lead")));
    for (const char* own : {"set", "board", "strips", "fold"}) {
        QVERIFY2(!lyrics->property(QStringLiteral("lyricStyle"))->options.contains(QString::fromLatin1(own)), own);
    }

    // The gradient card is a card beside the aura, not in its place.
    const QStringList cards = lyrics->property(QStringLiteral("cardStyle"))->options;
    QVERIFY(cards.contains(QStringLiteral("aura")));
    QVERIFY(cards.contains(QStringLiteral("gradient")));
}

void TestPropertySchema::offersAShaderOnlyTheSettingsItAnswers() {
    const LayerSchema* toy = styleSchema().layer(QStringLiteral("shadertoy"));
    QVERIFY(toy != nullptr);

    const PropertySpec* colour = toy->property(QStringLiteral("color"));
    const PropertySpec* cover = toy->property(QStringLiteral("showCover"));
    const PropertySpec* speed = toy->property(QStringLiteral("speed"));
    const PropertySpec* size = toy->property(QStringLiteral("size"));
    QVERIFY(colour != nullptr && cover != nullptr && speed != nullptr && size != nullptr);

    // A shader that says it answers a colour and the cover is offered
    // both; one that says nothing of them, neither.
    QVariantMap answers{{QStringLiteral("features"), QStringLiteral("colour, cover")},
                        {QStringLiteral("fillScreen"), true}};
    QVERIFY(colour->appliesTo(answers));
    QVERIFY(cover->appliesTo(answers));
    QVERIFY(!speed->appliesTo(answers));

    const QVariantMap plain{{QStringLiteral("features"), QStringLiteral("speed")},
                            {QStringLiteral("fillScreen"), true}};
    QVERIFY(!colour->appliesTo(plain));
    QVERIFY(speed->appliesTo(plain));

    // Its size and place for one that places itself, filling the screen
    // or not: it is told where to draw whichever it does, and the switch
    // for the whole screen is not offered to it.
    QVERIFY(!size->appliesTo(answers));
    const QVariantMap placed{{QStringLiteral("features"), QStringLiteral("place")},
                             {QStringLiteral("fillScreen"), true}};
    QVERIFY(size->appliesTo(placed));

    // A shader of the user's own, only once it no longer fills the screen.
    QVariantMap custom{{QStringLiteral("features"), QStringLiteral("custom")},
                       {QStringLiteral("fillScreen"), true}};
    QVERIFY(!size->appliesTo(custom));
    custom.insert(QStringLiteral("fillScreen"), false);
    QVERIFY(size->appliesTo(custom));
    const QVariantMap boxed{{QStringLiteral("features"), QStringLiteral("speed, box")},
                            {QStringLiteral("fillScreen"), false}};
    QVERIFY(size->appliesTo(boxed));

    // The cover's colours are a switch of the one that has colours of its
    // own, off until asked for, and not the same thing as showing the cover.
    const PropertySpec* taken = toy->property(QStringLiteral("coverColours"));
    QVERIFY(taken != nullptr);
    QCOMPARE(taken->defaultValue.toBool(), false);
    QVERIFY(!taken->appliesTo(answers));
    const QVariantMap coloured{{QStringLiteral("features"), QStringLiteral("colour, coverColours")}};
    QVERIFY(taken->appliesTo(coloured));
    QVERIFY(!cover->appliesTo(coloured));

    // One that runs the whole way across has a size and a place down the
    // screen, and none across it.
    const PropertySpec* down = toy->property(QStringLiteral("y"));
    const PropertySpec* sideways = toy->property(QStringLiteral("x"));
    QVERIFY(down != nullptr && sideways != nullptr);
    const QVariantMap across{{QStringLiteral("features"), QStringLiteral("colour, across")},
                             {QStringLiteral("fillScreen"), false}};
    QVERIFY(size->appliesTo(across));
    QVERIFY(down->appliesTo(across));
    QVERIFY(!sideways->appliesTo(across));

    // A theme's own shader is offered none of what a shader of the user's
    // own is: which file, the resolution, blending, the whole screen.
    const PropertySpec* file = toy->property(QStringLiteral("shader"));
    const PropertySpec* blend = toy->property(QStringLiteral("blendMode"));
    QVERIFY(file != nullptr && blend != nullptr);
    QVERIFY(!file->appliesTo(plain));
    QVERIFY(!blend->appliesTo(plain));

    // Which is everything, and what a new shader layer starts as.
    QCOMPARE(toy->property(QStringLiteral("features"))->defaultValue.toString(),
             QStringLiteral("custom,speed"));
    const QVariantMap own{{QStringLiteral("features"), QStringLiteral("custom,speed")},
                          {QStringLiteral("fillScreen"), false}};
    QVERIFY(file->appliesTo(own));
    QVERIFY(blend->appliesTo(own));
    QVERIFY(size->appliesTo(own));

    // And it is laid over or added, nothing else.
    QCOMPARE(blend->options, QStringList({QStringLiteral("normal"), QStringLiteral("add")}));
}

void TestPropertySchema::everyKeyIsUniqueWithinItsLayer() {
    for (const LayerSchema& layer : styleSchema().layers()) {
        QSet<QString> seen;
        for (const PropertySpec& spec : layer.properties) {
            // Two properties with one key means one of them can never be set:
            // a document holds one value per key.
            QVERIFY2(!seen.contains(spec.key),
                     qPrintable(layer.type + QStringLiteral(" has two \"") + spec.key +
                                QStringLiteral("\"")));
            seen.insert(spec.key);
        }
    }
}

void TestPropertySchema::everyNumberHasARangeItsDefaultFitsIn() {
    for (const LayerSchema& layer : styleSchema().layers()) {
        for (const PropertySpec& spec : layer.properties) {
            if (!spec.isNumeric()) {
                continue;
            }

            const QString where = layer.type + QLatin1Char('.') + spec.key;
            QVERIFY2(spec.maximum > spec.minimum, qPrintable(where));
            QVERIFY2(spec.step > 0, qPrintable(where));

            // A default outside the range would be clamped the first time it
            // was written, so a document could never be saved unchanged.
            const qreal value = spec.defaultValue.toDouble();
            QVERIFY2(value >= spec.minimum && value <= spec.maximum, qPrintable(where));
        }
    }
}

void TestPropertySchema::everyChoiceDefaultsToOneOfItsOwnOptions() {
    for (const LayerSchema& layer : styleSchema().layers()) {
        for (const PropertySpec& spec : layer.properties) {
            if (spec.type != PropertyType::Enum) {
                continue;
            }

            const QString where = layer.type + QLatin1Char('.') + spec.key;
            QVERIFY2(spec.options.size() >= 2, qPrintable(where));
            QVERIFY2(spec.options.contains(spec.defaultValue.toString()), qPrintable(where));
        }
    }
}

void TestPropertySchema::everyColourDefaultsToAColourThatCanBeRead() {
    for (const LayerSchema& layer : styleSchema().layers()) {
        for (const PropertySpec& spec : layer.properties) {
            if (spec.type != PropertyType::Color) {
                continue;
            }

            QVERIFY2(spec.defaultValue.value<QColor>().isValid(),
                     qPrintable(layer.type + QLatin1Char('.') + spec.key));
        }
    }
}

void TestPropertySchema::theDefaultsCoverEveryPropertyOfTheLayer() {
    for (const LayerSchema& layer : styleSchema().layers()) {
        const QVariantMap defaults = layer.defaults();

        // A document is read on top of these, so a property missing here is a
        // property the view would read as nothing at all.
        QCOMPARE(defaults.size(), layer.properties.size());
        for (const PropertySpec& spec : layer.properties) {
            QVERIFY2(defaults.contains(spec.key),
                     qPrintable(layer.type + QLatin1Char('.') + spec.key));
        }
    }
}

void TestPropertySchema::offersTheTwoLayersTheViewDraws() {
    QVERIFY(styleSchema().layer(QString::fromUtf8(kBackgroundLayerId)) != nullptr);
    QVERIFY(styleSchema().layer(QString::fromUtf8(kLyricsLayerId)) != nullptr);
}

void TestPropertySchema::findsNoLayerItWasNotGiven() {
    QCOMPARE(styleSchema().layer(QStringLiteral("no-such-layer")), nullptr);
    QCOMPARE(styleSchema().layer(QString{}), nullptr);
}

void TestPropertySchema::findsNoPropertyTheLayerDoesNotHave() {
    const LayerSchema* layer = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(layer != nullptr);

    QVERIFY(layer->property(QStringLiteral("fontSizePx")) != nullptr);
    QCOMPARE(layer->property(QStringLiteral("fontSizeInches")), nullptr);
}

void TestPropertySchema::keepsANumberInsideItsRange_data() {
    QTest::addColumn<QVariant>("given");
    QTest::addColumn<int>("expected");

    QTest::newRow("far too large") << QVariant(100000) << 400;
    QTest::newRow("far too small") << QVariant(-5) << 8;
    QTest::newRow("at the bottom") << QVariant(8) << 8;
    QTest::newRow("at the top") << QVariant(400) << 400;
    QTest::newRow("in the middle") << QVariant(34) << 34;
}

void TestPropertySchema::keepsANumberInsideItsRange() {
    QFETCH(QVariant, given);
    QFETCH(int, expected);

    const LayerSchema* layer = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(layer != nullptr);
    const PropertySpec* spec = layer->property(QStringLiteral("fontSizePx"));
    QVERIFY(spec != nullptr);

    // A hand-edited document with a nonsensical number produces an odd
    // looking view, never an unusable one.
    QCOMPARE(spec->coerce(given).toInt(), expected);
}

void TestPropertySchema::roundsARealOntoAWholeNumber() {
    const PropertySpec spec = numberFrom(0, 100, PropertyType::Int);

    // Sliders hand back fractions. A pixel count is a whole number.
    QCOMPARE(spec.coerce(QVariant(41.6)).toInt(), 42);
    QCOMPARE(spec.coerce(QVariant(41.2)).typeId(), QMetaType::Int);
}

void TestPropertySchema::readsAColourWrittenAsText() {
    const LayerSchema* layer = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(layer != nullptr);
    const PropertySpec* spec = layer->property(QStringLiteral("activeColor"));
    QVERIFY(spec != nullptr);

    // Theme files are written by hand, so colours arrive as text.
    QCOMPARE(spec->coerce(QVariant(QStringLiteral("#ff0000"))).value<QColor>(), QColor(0xff, 0, 0));
    QCOMPARE(spec->coerce(QVariant::fromValue(QColor(0, 0xff, 0))).value<QColor>(),
             QColor(0, 0xff, 0));
}

void TestPropertySchema::refusesAColourThatIsNotOne() {
    const LayerSchema* layer = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(layer != nullptr);
    const PropertySpec* spec = layer->property(QStringLiteral("activeColor"));
    QVERIFY(spec != nullptr);

    // Applying it would have left the words invisible rather than merely odd.
    QVERIFY(!spec->coerce(QVariant(QStringLiteral("not a colour"))).isValid());
}

void TestPropertySchema::refusesAChoiceNobodyDeclared() {
    const LayerSchema* layer = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(layer != nullptr);
    const PropertySpec* spec = layer->property(QStringLiteral("anchor"));
    QVERIFY(spec != nullptr);

    QVERIFY(spec->coerce(QVariant(QStringLiteral("center"))).isValid());

    // The view has nothing to do with a name it has never heard of, so it is
    // refused here rather than quietly falling through later.
    QVERIFY(!spec->coerce(QVariant(QStringLiteral("diagonal"))).isValid());
}

void TestPropertySchema::refusesAValueOfTheWrongType_data() {
    QTest::addColumn<QString>("key");
    QTest::addColumn<QVariant>("given");

    QTest::newRow("words where a number belongs")
        << QStringLiteral("fontSizePx") << QVariant(QStringLiteral("big"));
    QTest::newRow("a switch where a number belongs")
        << QStringLiteral("fontSizePx") << QVariant(true);
    QTest::newRow("a number where a switch belongs") << QStringLiteral("anchor") << QVariant(3);
    QTest::newRow("a number where a colour belongs")
        << QStringLiteral("activeColor") << QVariant(0xff0000);
    QTest::newRow("a number where words belong") << QStringLiteral("fontFamily") << QVariant(12);
    QTest::newRow("nothing at all") << QStringLiteral("fontSizePx") << QVariant();
}

void TestPropertySchema::refusesAValueOfTheWrongType() {
    QFETCH(QString, key);
    QFETCH(QVariant, given);

    const LayerSchema* layer = styleSchema().layer(QString::fromUtf8(kLyricsLayerId));
    QVERIFY(layer != nullptr);
    const PropertySpec* spec = layer->property(key);
    QVERIFY(spec != nullptr);

    QVERIFY(!spec->coerce(given).isValid());
}

QTEST_GUILESS_MAIN(TestPropertySchema)

#include "tst_property_schema.moc"
