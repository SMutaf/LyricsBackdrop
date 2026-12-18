#include "style/property_schema.h"

#include <QColor>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariant>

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
