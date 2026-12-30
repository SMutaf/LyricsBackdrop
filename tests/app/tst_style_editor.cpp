#include "app/style_editor.h"
#include "style/property_schema.h"
#include "style/style_document.h"

#include <QAbstractItemModel>
#include <QColor>
#include <QObject>
#include <QSet>
#include <QFile>
#include <QSignalSpy>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariantList>
#include <QVariantMap>

using lw::app::StyleEditor;
using lw::app::StylePropertyModel;
using lw::style::LayerSchema;
using lw::style::PropertySpec;
using lw::style::StyleDocument;
using lw::style::styleSchema;

namespace {

const QString kLyrics = QStringLiteral("lyrics");

[[nodiscard]] QString roleOf(const QAbstractItemModel& model, int row, int role) {
    return model.data(model.index(row, 0), role).toString();
}

// Every key the editor is currently offering, whichever layer it is on.
[[nodiscard]] QSet<QString> keysOnOffer(const QAbstractItemModel& model) {
    QSet<QString> keys;
    for (int row = 0; row < model.rowCount(); ++row) {
        keys.insert(roleOf(model, row, StylePropertyModel::KeyRole));
    }
    return keys;
}

}  // namespace

class TestStyleEditor : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void offersEveryCategoryTheLookHasSomethingIn();
    void offersTheAdvancedNumbersOnlyWhereThereAreAny();
    void opensOnTheFirstCategory();
    void refusesACategoryNobodyDeclared();
    void buildsTheControlsFromTheSchema();
    void everyPropertyInTheSchemaCanBeReached();
    void describesEachControlWellEnoughToBuildIt();
    void onlyAsksForControlsTheEditorCanBuild();
    void changingCategoryRebuildsTheControls();

    void showsAnEditAtOnce();
    void leavesTheWordsAsTheyAreWithACard();
    void leavesTheCardAsItIsWithNoWords();
    void keepsAnEditThatIsNotPartOfADrag();
    void refusesAValueTheSchemaWouldNotTake();
    void leavesTheControlsInPlaceWhileAValueChanges();

    void makesOneStepOutOfAWholeDrag();
    void makesNoStepAtAllOutOfADragThatWentNowhere();
    void stillShowsEveryMomentOfADrag();

    void goesBackAStep();
    void goesForwardAgain();
    void keepsWhatItWentBackTo();
    void cutsOffWhatWasAheadWhenEditedOver();
    void hasNowhereToGoAtTheStart();
    void forgetsTheOldestStepsEventually();

    void putsOnePropertyBack();
    void putsEverythingBack();
    void startsWithAStyleAsTheGalleryGivesIt();
    void countsAResetAsAStep();
    void saysWhenThereIsNothingToReset();

    void startsTheHistoryAgainForANewDocument();

    void takesAWholeThemeAsOneStep();
    void keepsAThemeThatWasChosen();
    void ignoresAThemeThatIsTheLookAlready();
    void bringsTheFloatingCardBlended();
    void bringsTheWideCardsSmall();
    void bringsAStyleWithTheRoomItIsDrawnFor();
    void showsOnlyTheSettingsOfTheThingInHand();
    void keepsTheSettingsOfEachStyleApart();
    void keepsTheSettingsOfEachThemeApart();
    void drawsAKeptThemeAsTheThemeIsNow();
};

void TestStyleEditor::initTestCase() {
    qRegisterMetaType<StyleDocument>();
}

void TestStyleEditor::keepsTheSettingsOfEachStyleApart() {
    StyleEditor editor;
    const QString style = QStringLiteral("lyricStyle");
    const QString card = QStringLiteral("cardStyle");
    const QString size = QStringLiteral("fontSizePx");
    const auto sizeNow = [&] { return editor.document().value(kLyrics, size).toInt(); };
    const int usual = sizeNow();

    editor.setValue(kLyrics, style, QStringLiteral("rail"));
    editor.setValue(kLyrics, size, usual + 20);

    // Another comes as it is, a card too.
    editor.setValue(kLyrics, style, QStringLiteral("slab"));
    QCOMPARE(sizeNow(), usual);
    QVERIFY(editor.wordsAreDefault());
    editor.setValue(kLyrics, size, usual + 7);
    editor.setValue(kLyrics, card, QStringLiteral("vinyl"));
    QCOMPARE(sizeNow(), usual);

    // And each comes back as it was left, after a restart as well.
    StyleEditor later;
    later.setKept(editor.kept());
    later.setDocument(editor.document());
    QCOMPARE(later.documentWith(style, QStringLiteral("rail")).value(kLyrics, size).toInt(), usual + 20);
    QCOMPARE(later.documentWith(card, QStringLiteral("none")).value(kLyrics, size).toInt(), usual + 7);

    editor.setValue(kLyrics, style, QStringLiteral("rail"));
    QCOMPARE(sizeNow(), usual + 20);
    QCOMPARE(editor.document().value(kLyrics, card).toString(), QStringLiteral("none"));

    // One press and it is as it came, the style itself staying; and the
    // other is not touched.
    editor.resetWords();
    QCOMPARE(sizeNow(), usual);
    QCOMPARE(editor.document().value(kLyrics, style).toString(), QStringLiteral("rail"));
    editor.setValue(kLyrics, style, QStringLiteral("slab"));
    QCOMPARE(sizeNow(), usual + 7);
    editor.setValue(kLyrics, style, QStringLiteral("rail"));
    QCOMPARE(sizeNow(), usual);
}

void TestStyleEditor::keepsTheSettingsOfEachThemeApart() {
    const auto themed = [](const QString& name, const char* type) {
        StyleDocument theme = StyleDocument::defaults();
        theme.setName(name);
        theme.addElement(QString::fromUtf8(type));
        return theme;
    };
    const StyleDocument one = themed(QStringLiteral("One"), lw::style::kPixelHeartType);
    const StyleDocument two = themed(QStringLiteral("Two"), lw::style::kInkType);
    const QString shape = one.layerIds().last();
    const QString colour = QStringLiteral("color");

    StyleEditor editor;
    editor.applyTheme(one);
    editor.setValue(shape, colour, QStringLiteral("#00ff00"));
    const StyleDocument changed = editor.document();

    editor.applyTheme(two);
    QCOMPARE(editor.document(), two);
    editor.applyTheme(one);
    QCOMPARE(editor.document(), changed);

    // Nor does an undo lose what was kept of it.
    editor.undo();
    QCOMPARE(editor.document(), two);
    editor.applyTheme(one);
    QCOMPARE(editor.document(), changed);

    // Chosen again while in use, it stays as it is; taken, it is as given.
    editor.applyTheme(one);
    QCOMPARE(editor.document(), changed);
    editor.takeTheme(one);
    QCOMPARE(editor.document(), one);
    editor.applyTheme(two);
    editor.applyTheme(one);
    QCOMPARE(editor.document(), one);
}

// A theme kept with the user's own settings is drawn with the shader the
// theme has now, and offers what it offers now.
void TestStyleEditor::drawsAKeptThemeAsTheThemeIsNow() {
    const QString features = QStringLiteral("features");
    const QString shader = QStringLiteral("shader");
    const QString glow = QStringLiteral("glow");

    StyleDocument then = StyleDocument::defaults();
    then.setName(QStringLiteral("Heart"));
    const QString id = then.addElement(QString::fromUtf8(lw::style::kShadertoyType));
    then.setValue(id, shader, QStringLiteral("builtin:old"));
    then.setValue(id, features, QStringLiteral("glow"));

    StyleDocument now = then;
    now.setValue(id, shader, QStringLiteral("builtin:new"));
    now.setValue(id, features, QStringLiteral("glow,coverColours"));

    StyleEditor editor;
    editor.applyTheme(then);
    editor.setValue(id, glow, 0.8);
    editor.applyTheme(StyleDocument::defaults());
    editor.applyTheme(now);
    QCOMPARE(editor.document().value(id, shader).toString(), QStringLiteral("builtin:new"));
    QCOMPARE(editor.document().value(id, features).toString(), QStringLiteral("glow,coverColours"));
    QCOMPARE(editor.document().value(id, glow).toReal(), 0.8);

    // A theme that leaves its shader to the user leaves it alone.
    now.setValue(id, features, QStringLiteral("custom"));
    now.setName(QStringLiteral("Own"));
    editor.applyTheme(now);
    editor.setValue(id, shader, QStringLiteral("mine.glsl"));
    editor.applyTheme(StyleDocument::defaults());
    editor.applyTheme(now);
    QCOMPARE(editor.document().value(id, shader).toString(), QStringLiteral("mine.glsl"));
}

void TestStyleEditor::showsOnlyTheSettingsOfTheThingInHand() {
    StyleDocument document = StyleDocument::defaults();
    const QString shape = document.addElement(QString::fromUtf8(lw::style::kPixelHeartType));
    QVERIFY(!shape.isEmpty());

    StyleEditor editor;
    editor.setDocument(document);
    const QString colours = QString::fromUtf8(lw::style::kGroupColors);
    StylePropertyModel* model = editor.propertiesFor(colours);

    const auto layers = [model] {
        QSet<QString> seen;
        for (int row = 0; row < model->rowCount(); ++row) {
            seen.insert(roleOf(*model, row, StylePropertyModel::LayerIdRole));
        }
        return seen;
    };

    // Both, until one is taken in hand.
    QVERIFY(layers().contains(kLyrics));
    QVERIFY(layers().contains(shape));

    editor.setScope(QStringLiteral("scene"));
    QCOMPARE(layers(), QSet<QString>{shape});

    // And a reset there leaves the words' colours alone.
    editor.setValue(kLyrics, QStringLiteral("shadowColor"), QStringLiteral("#ff0000"));
    editor.setValue(shape, QStringLiteral("color"), QStringLiteral("#00ff00"));
    QCOMPARE(layers(), QSet<QString>{shape});
    editor.resetGroup(colours);
    QVERIFY(editor.document().isDefault(shape, QStringLiteral("color")));
    QVERIFY(!editor.document().isDefault(kLyrics, QStringLiteral("shadowColor")));

    editor.setScope(QStringLiteral("words"));
    QVERIFY(layers().contains(kLyrics));
    QVERIFY(!layers().contains(shape));
}

void TestStyleEditor::offersEveryCategoryTheLookHasSomethingIn() {
    StyleEditor editor;

    const auto idsOf = [](const QVariantList& categories) {
        QStringList ids;
        for (const QVariant& entry : categories) {
            const QVariantMap category = entry.toMap();
            ids.append(category.value(QStringLiteral("id")).toString());
        }
        return ids;
    };

    for (const QVariant& entry : editor.categories()) {
        const QVariantMap category = entry.toMap();
        QVERIFY(!category.value(QStringLiteral("id")).toString().isEmpty());
        QVERIFY(!category.value(QStringLiteral("label")).toString().isEmpty());
    }

    // A look with nothing but words and a backdrop has nothing to say
    // about shapes, so there is no row that answers nothing when clicked.
    QVERIFY(!idsOf(editor.categories()).contains(QString::fromUtf8(lw::style::kGroupShape)));

    StyleDocument withAShape = StyleDocument::defaults();
    QVERIFY(!withAShape.addElement(QString::fromUtf8(lw::style::kPixelHeartType)).isEmpty());
    editor.setDocument(withAShape);

    // A heart's size, like where it is, is under Place.
    QVERIFY(idsOf(editor.categories()).contains(QString::fromUtf8(lw::style::kGroupPlace)));
}

void TestStyleEditor::offersTheAdvancedNumbersOnlyWhereThereAreAny() {
    StyleEditor editor;

    const auto idsOf = [](const QVariantList& categories) {
        QStringList ids;
        for (const QVariant& entry : categories) {
            ids.append(entry.toMap().value(QStringLiteral("id")).toString());
        }
        return ids;
    };

    // Most things have no numbers behind them worth arguing about, so the
    // heading is not there to be clicked.
    QVERIFY(!idsOf(editor.categories()).contains(QString::fromUtf8(lw::style::kGroupAdvanced)));

    StyleDocument withInk = StyleDocument::defaults();
    const QString id = withInk.addElement(QString::fromUtf8(lw::style::kInkType));
    QVERIFY(!id.isEmpty());
    editor.setDocument(withInk);

    QVERIFY(idsOf(editor.categories()).contains(QString::fromUtf8(lw::style::kGroupAdvanced)));

    // And what is under it is every number the flow is tuned by, each one
    // something that can be dragged while the preview runs.
    editor.setCategory(QString::fromUtf8(lw::style::kGroupAdvanced));

    QStringList offered;
    const QAbstractItemModel* model = editor.properties();
    for (int row = 0; row < model->rowCount(); ++row) {
        offered.append(roleOf(*model, row, StylePropertyModel::KeyRole));
    }

    for (const QString& wanted : {QStringLiteral("life"),
                                  QStringLiteral("flowSpeed"),
                                  QStringLiteral("trailLength"),
                                  QStringLiteral("lineWidth"),
                                  QStringLiteral("taper"),
                                  QStringLiteral("coreGlow"),
                                  QStringLiteral("emission"),
                                  QStringLiteral("coherence"),
                                  QStringLiteral("noiseScale"),
                                  QStringLiteral("debugOverlay")}) {
        QVERIFY2(offered.contains(wanted), qPrintable(wanted));
    }
}

void TestStyleEditor::opensOnTheFirstCategory() {
    const StyleEditor editor;

    // Opening on nothing would mean an empty panel beside a full preview.
    QCOMPARE(editor.category(), styleSchema().groups().first().id);
}

void TestStyleEditor::refusesACategoryNobodyDeclared() {
    StyleEditor editor;
    const QString opened = editor.category();

    editor.setCategory(QStringLiteral("sparkles"));

    QCOMPARE(editor.category(), opened);
}

void TestStyleEditor::buildsTheControlsFromTheSchema() {
    StyleEditor editor;
    editor.setCategory(QString::fromUtf8(lw::style::kGroupText));

    const QAbstractItemModel* model = editor.properties();
    QVERIFY(model != nullptr);

    const LayerSchema* layer = styleSchema().layer(kLyrics);
    QVERIFY(layer != nullptr);

    int expected = 0;
    for (const PropertySpec& spec : layer->properties) {
        if (spec.group == QString::fromUtf8(lw::style::kGroupText)) {
            ++expected;
        }
    }

    QCOMPARE(model->rowCount(), expected);
    QVERIFY(keysOnOffer(*model).contains(QStringLiteral("fontWeight")));
}

void TestStyleEditor::everyPropertyInTheSchemaCanBeReached() {
    StyleEditor editor;

    // A backdrop with no dim has nothing to colour, pad or soften.
    editor.setValue(QStringLiteral("background"), QStringLiteral("dimOpacity"), 0.5);

    // A property that belongs to one choice is only offered while that
    // choice is made, so each of those is asked for in its own right, with the
    // other choice it needs where it needs two.
    QStringList conditions;
    for (const LayerSchema& layer : styleSchema().layers()) {
        for (const PropertySpec& spec : layer.properties) {
            if (!spec.dependsOnKey.isEmpty() && !spec.dependsOnValues.isEmpty()) {
                QString condition = spec.dependsOnKey + QLatin1Char('=') + spec.dependsOnValues.first();
                if (!spec.alsoDependsOnKey.isEmpty() && !spec.alsoDependsOnValues.isEmpty()) {
                    condition.prepend(spec.alsoDependsOnKey + QLatin1Char('=') +
                                      spec.alsoDependsOnValues.first() + QLatin1Char('&'));
                }
                conditions.append(condition);
            }
        }
    }

    conditions.removeDuplicates();
    conditions.prepend(QString{});

    QSet<QString> reached;
    for (const QString& condition : conditions) {
        if (!condition.isEmpty()) {
            for (const QString& one : condition.split(QLatin1Char('&'))) {
                const QStringList parts = one.split(QLatin1Char('='));
                // A switch takes on or off, and no text saying so.
                const bool isSwitch = parts.last() == QStringLiteral("true");
                editor.setValue(QStringLiteral("lyrics"), parts.first(),
                                isSwitch ? QVariant(true) : QVariant(parts.last()));
            }
        }

        for (const QVariant& entry : editor.categories()) {
            editor.setCategory(entry.toMap().value(QStringLiteral("id")).toString());

            const QAbstractItemModel* model = editor.properties();
            for (int row = 0; row < model->rowCount(); ++row) {
                reached.insert(roleOf(*model, row, StylePropertyModel::LayerIdRole) +
                               QLatin1Char('.') + roleOf(*model, row, StylePropertyModel::KeyRole));
            }
        }
    }

    // This is the architecture requirement as a test. A property added to the
    // schema has to turn up in the editor without a line being written for
    // it, so a property that belongs to no category is one nobody can change.
    // Held in a name of its own. Walking StyleDocument::defaults().layers()
    // straight walks a list belonging to a document that was already gone:
    // a range-for keeps the last temporary alive and not the one whose
    // member handed out the reference, so every layer read out of it is
    // whatever is left on the stack. It passed for months and then stopped.
    const StyleDocument defaults = StyleDocument::defaults();

    for (const lw::style::StyleLayer& layer : defaults.layers()) {
        const LayerSchema* schema = styleSchema().layer(layer.type);
        QVERIFY(schema != nullptr);

        for (const PropertySpec& spec : schema->properties) {
            // Moved on the preview, or kept for a theme to say: no row.
            if (spec.control == QStringLiteral("canvas")) {
                continue;
            }
            const QString where = layer.id + QLatin1Char('.') + spec.key;
            QVERIFY2(reached.contains(where), qPrintable(where));
        }
    }
}

void TestStyleEditor::describesEachControlWellEnoughToBuildIt() {
    StyleEditor editor;

    for (const QVariant& entry : editor.categories()) {
        editor.setCategory(entry.toMap().value(QStringLiteral("id")).toString());

        const QAbstractItemModel* model = editor.properties();
        for (int row = 0; row < model->rowCount(); ++row) {
            const QModelIndex index = model->index(row, 0);
            const QString where = roleOf(*model, row, StylePropertyModel::KeyRole);

            // The editor builds a control out of these and nothing else.
            QVERIFY2(!index.data(StylePropertyModel::LabelRole).toString().isEmpty(),
                     qPrintable(where));
            QVERIFY2(!index.data(StylePropertyModel::TypeRole).toString().isEmpty(),
                     qPrintable(where));
            QVERIFY2(index.data(StylePropertyModel::ValueRole).isValid(), qPrintable(where));

            const QString type = index.data(StylePropertyModel::TypeRole).toString();
            if (type == QStringLiteral("int") || type == QStringLiteral("real")) {
                QVERIFY2(index.data(StylePropertyModel::MaximumRole).toDouble() >
                             index.data(StylePropertyModel::MinimumRole).toDouble(),
                         qPrintable(where));
                QVERIFY2(index.data(StylePropertyModel::StepRole).toDouble() > 0,
                         qPrintable(where));
            }
            if (type == QStringLiteral("enum")) {
                QVERIFY2(!index.data(StylePropertyModel::OptionsRole).toStringList().isEmpty(),
                         qPrintable(where));
            }
        }
    }
}

void TestStyleEditor::onlyAsksForControlsTheEditorCanBuild() {
    // A property may ask for a better control than its type would give. The
    // editor can build these and no others, so a hint it has never heard of
    // would leave that property with no control at all.
    static const QStringList known = {
        QStringLiteral("anchorGrid"),
        QStringLiteral("alignment"),
        QStringLiteral("fontFamily"),
        QStringLiteral("rows"),
        QStringLiteral("wordSwitch"),

        // Shown as nothing at all: the points of a path are dragged on the
        // preview rather than typed into a panel, and the lyric style is
        // picked from cards above the settings rather than from a row of
        // names, because what a style does cannot be read off its name.
        QStringLiteral("canvas"),
        QStringLiteral("cards"),
    };

    for (const LayerSchema& layer : styleSchema().layers()) {
        for (const PropertySpec& spec : layer.properties) {
            if (!spec.variantControl.isEmpty()) {
                QVERIFY2(known.contains(spec.variantControl),
                         qPrintable(layer.type + QLatin1Char('.') + spec.key + QStringLiteral(" asks for \"") +
                                    spec.variantControl + QStringLiteral("\", which the editor cannot build")));
            }
            if (spec.control.isEmpty()) {
                continue;
            }

            // Or pictures of each value, from a folder of the gallery's
            // pictures: which needs one picture for every value offered.
            if (spec.control.startsWith(QStringLiteral("pictures:"))) {
                const QString folder = spec.control.mid(QStringLiteral("pictures:").size());
                for (const QString& option : spec.options) {
                    const QString picture =
                        QStringLiteral(":/lw/app/previews/%1/%2.jpg").arg(folder, option);
                    QVERIFY2(QFile::exists(picture),
                             qPrintable(layer.type + QLatin1Char('.') + spec.key +
                                        QStringLiteral(" has no picture for ") + option));

                    // Each look of the orb is a shader named after it.
                    if (folder == QStringLiteral("orb-looks")) {
                        const QString shader = QStringLiteral(":/lw/shadertoy/orb_%1.glsl").arg(option);
                        QVERIFY2(QFile::exists(shader), qPrintable(shader));
                    }
                }
                continue;
            }

            QVERIFY2(known.contains(spec.control),
                     qPrintable(layer.type + QLatin1Char('.') + spec.key +
                                QStringLiteral(" asks for \"") + spec.control +
                                QStringLiteral("\", which the editor cannot build")));
        }
    }
}

void TestStyleEditor::changingCategoryRebuildsTheControls() {
    StyleEditor editor;
    QSignalSpy spy(&editor, &StyleEditor::categoryChanged);
    QVERIFY(spy.isValid());

    editor.setCategory(QString::fromUtf8(lw::style::kGroupColors));

    QCOMPARE(spy.count(), 1);
    QVERIFY(keysOnOffer(*editor.properties()).contains(QStringLiteral("statusColor")));
    QVERIFY(!keysOnOffer(*editor.properties()).contains(QStringLiteral("fontWeight")));
}

void TestStyleEditor::leavesTheWordsAsTheyAreWithACard() {
    StyleEditor editor;
    const QString lyrics = QStringLiteral("lyrics");
    const auto value = [&editor, &lyrics](const char* key) {
        return editor.document().resolved(lyrics).value(QString::fromLatin1(key)).toString();
    };

    // No words on the wallpaper, then a card: it has its own in it, so there
    // are still none on the wallpaper, with it and after it.
    editor.setValue(lyrics, QStringLiteral("lyricStyle"), QStringLiteral("none"));
    editor.setValue(lyrics, QStringLiteral("cardStyle"), QStringLiteral("polaroid"));
    QCOMPARE(value("cardStyle"), QStringLiteral("polaroid"));
    QCOMPARE(value("lyricStyle"), QStringLiteral("none"));
    editor.setValue(lyrics, QStringLiteral("cardStyle"), QStringLiteral("none"));
    QCOMPARE(value("cardStyle"), QStringLiteral("none"));
    QCOMPARE(value("lyricStyle"), QStringLiteral("none"));

    // A style of words already chosen is left as it is.
    editor.setValue(lyrics, QStringLiteral("lyricStyle"), QStringLiteral("karaoke"));
    editor.setValue(lyrics, QStringLiteral("cardStyle"), QStringLiteral("glass"));
    QCOMPARE(value("lyricStyle"), QStringLiteral("karaoke"));

    // A card shows its words its own way, so choosing a style of words
    // with one up puts the words on the wallpaper: the card goes, as the
    // same one step.
    editor.setValue(lyrics, QStringLiteral("lyricStyle"), QStringLiteral("fade"));
    QCOMPARE(value("lyricStyle"), QStringLiteral("fade"));
    QCOMPARE(value("cardStyle"), QStringLiteral("none"));
    editor.undo();
    QCOMPARE(value("lyricStyle"), QStringLiteral("karaoke"));
    QCOMPARE(value("cardStyle"), QStringLiteral("glass"));
}

void TestStyleEditor::leavesTheCardAsItIsWithNoWords() {
    // No words is said of the ones on the wallpaper. A card and the words in
    // it are another thing: nothing of it changes, down to the settings there
    // are for it.
    const QString lyrics = QStringLiteral("lyrics");
    const lw::style::LayerSchema* schema = lw::style::styleSchema().layer(lyrics);
    for (const QString& card : schema->property(QStringLiteral("cardStyle"))->options) {
        if (card == QStringLiteral("none")) {
            continue;
        }
        StyleEditor editor;
        editor.setValue(lyrics, QStringLiteral("cardStyle"), card);
        editor.setValue(lyrics, QStringLiteral("cardSize"), 0.44);
        const QVariantMap before = editor.document().resolved(lyrics);

        editor.setValue(lyrics, QStringLiteral("lyricStyle"), QStringLiteral("none"));
        QVERIFY(!editor.hasLyricStyle());
        QVERIFY(editor.hasCard());
        QVariantMap after = editor.document().resolved(lyrics);
        for (const lw::style::PropertySpec& spec : schema->properties) {
            QVERIFY2(spec.appliesTo(before) == spec.appliesTo(after), qPrintable(card + QLatin1Char(' ') + spec.key));
        }
        after.insert(QStringLiteral("lyricStyle"), before.value(QStringLiteral("lyricStyle")));
        QCOMPARE(after, before);
    }
}

void TestStyleEditor::showsAnEditAtOnce() {
    StyleEditor editor;
    QSignalSpy shown(&editor, &StyleEditor::previewRequested);
    QVERIFY(shown.isValid());

    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);

    // Not on closing, not on a save button: the desktop has it before the
    // mouse is let go.
    QCOMPARE(shown.count(), 1);
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 52);
}

void TestStyleEditor::keepsAnEditThatIsNotPartOfADrag() {
    StyleEditor editor;
    QSignalSpy kept(&editor, &StyleEditor::committed);
    QVERIFY(kept.isValid());

    editor.setValue(kLyrics, QStringLiteral("anchor"), QStringLiteral("bottomRight"));

    QCOMPARE(kept.count(), 1);
    QVERIFY(editor.canUndo());
}

void TestStyleEditor::refusesAValueTheSchemaWouldNotTake() {
    StyleEditor editor;
    QSignalSpy shown(&editor, &StyleEditor::previewRequested);
    QSignalSpy kept(&editor, &StyleEditor::committed);

    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), QStringLiteral("big"));
    editor.setValue(kLyrics, QStringLiteral("anchor"), QStringLiteral("diagonal"));
    editor.setValue(QStringLiteral("sparkles"), QStringLiteral("amount"), 3);

    // Nothing changed, so nothing is shown, kept, or left to undo.
    QCOMPARE(shown.count(), 0);
    QCOMPARE(kept.count(), 0);
    QVERIFY(!editor.canUndo());
}

void TestStyleEditor::leavesTheControlsInPlaceWhileAValueChanges() {
    StyleEditor editor;
    editor.setCategory(QString::fromUtf8(lw::style::kGroupLyricStyle));

    QAbstractItemModel* model = editor.properties();
    QSignalSpy rebuilt(model, &QAbstractItemModel::modelReset);
    QSignalSpy updated(model, &QAbstractItemModel::dataChanged);
    QVERIFY(rebuilt.isValid());
    QVERIFY(updated.isValid());

    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);

    // The row is updated, not replaced. A list that was rebuilt would take
    // the slider the user is dragging with it.
    QCOMPARE(rebuilt.count(), 0);
    QCOMPARE(updated.count(), 1);
}

void TestStyleEditor::makesOneStepOutOfAWholeDrag() {
    StyleEditor editor;
    QSignalSpy kept(&editor, &StyleEditor::committed);

    editor.beginGesture();
    for (int size = 35; size <= 60; ++size) {
        editor.setValue(kLyrics, QStringLiteral("fontSizePx"), size);
    }
    editor.endGesture();

    // Twenty-six values on the way past, one thing to undo and one write to
    // the settings file.
    QCOMPARE(kept.count(), 1);
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 60);

    editor.undo();
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
}

void TestStyleEditor::makesNoStepAtAllOutOfADragThatWentNowhere() {
    StyleEditor editor;
    QSignalSpy kept(&editor, &StyleEditor::committed);

    editor.beginGesture();
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 48);
    editor.endGesture();

    // Picked up and put down again where it was. There is nothing to undo
    // because nothing happened.
    QCOMPARE(kept.count(), 0);
    QVERIFY(!editor.canUndo());
}

void TestStyleEditor::stillShowsEveryMomentOfADrag() {
    StyleEditor editor;
    QSignalSpy shown(&editor, &StyleEditor::previewRequested);

    editor.beginGesture();
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 40);
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 48);
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    editor.endGesture();

    // Coalescing is about the history, not about the picture. A slider that
    // only moved the lyrics once it was let go would be no use at all.
    QCOMPARE(shown.count(), 3);
}

void TestStyleEditor::goesBackAStep() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    editor.setValue(kLyrics, QStringLiteral("linesAbove"), 1);

    editor.undo();
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("linesAbove")).toInt(), 3);
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 52);

    editor.undo();
    QCOMPARE(editor.document(), StyleDocument::defaults());
    QVERIFY(!editor.canUndo());
}

void TestStyleEditor::goesForwardAgain() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);

    editor.undo();
    QVERIFY(editor.canRedo());

    editor.redo();
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 52);
    QVERIFY(!editor.canRedo());
}

void TestStyleEditor::keepsWhatItWentBackTo() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);

    QSignalSpy kept(&editor, &StyleEditor::committed);
    QSignalSpy shown(&editor, &StyleEditor::previewRequested);

    editor.undo();

    // Undoing changes the look the application keeps, not only the one it is
    // showing. Otherwise closing the editor would bring the undone edit back.
    QCOMPARE(kept.count(), 1);
    QCOMPARE(shown.count(), 1);
}

void TestStyleEditor::cutsOffWhatWasAheadWhenEditedOver() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    editor.undo();

    QVERIFY(editor.canRedo());
    editor.setValue(kLyrics, QStringLiteral("linesAbove"), 1);

    // There is no going forward to somewhere this history no longer leads.
    QVERIFY(!editor.canRedo());
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
}

void TestStyleEditor::hasNowhereToGoAtTheStart() {
    StyleEditor editor;

    QVERIFY(!editor.canUndo());
    QVERIFY(!editor.canRedo());

    // Asked anyway, which is what a keyboard shortcut does.
    editor.undo();
    editor.redo();
    QCOMPARE(editor.document(), StyleDocument::defaults());
}

void TestStyleEditor::forgetsTheOldestStepsEventually() {
    StyleEditor editor;

    for (int step = 0; step < StyleEditor::kMaxHistory + 50; ++step) {
        editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 8 + (step % 300));
    }

    // Bounded, so a long afternoon in the editor does not grow without end.
    int steps = 0;
    while (editor.canUndo()) {
        editor.undo();
        ++steps;

        QVERIFY2(steps <= StyleEditor::kMaxHistory, "the history is not bounded");
    }

    QCOMPARE(steps, StyleEditor::kMaxHistory - 1);
}

void TestStyleEditor::putsOnePropertyBack() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    editor.setValue(kLyrics, QStringLiteral("linesAbove"), 1);

    editor.resetValue(kLyrics, QStringLiteral("fontSizePx"));

    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 48);
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("linesAbove")).toInt(), 1);
}

void TestStyleEditor::putsEverythingBack() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    editor.setValue(QStringLiteral("background"), QStringLiteral("dimOpacity"), 0.9);

    editor.resetAll();

    QCOMPARE(editor.document(), StyleEditor::firstLook());
    QVERIFY(editor.isDefault());
}

void TestStyleEditor::startsWithAStyleAsTheGalleryGivesIt() {
    const StyleDocument first = StyleEditor::firstLook();
    const QString style = QStringLiteral("lyricStyle");
    QCOMPARE(first.value(kLyrics, style).toString(), QStringLiteral("swell"));
    QCOMPARE(first.value(kLyrics, QStringLiteral("cardStyle")).toString(), QStringLiteral("none"));
    QCOMPARE(first.layerIds(), StyleDocument::defaults().layerIds());

    // The room it is drawn for and its accent come with it, as they do for
    // somebody who picks it later.
    StyleEditor editor;
    QCOMPARE(editor.documentWith(style, QStringLiteral("swell")), first);

    // Nothing in it counts as changed.
    editor.setDocument(first);
    QVERIFY(editor.isDefault());
    QVERIFY(editor.wordsAreDefault());
}

void TestStyleEditor::countsAResetAsAStep() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    editor.resetAll();

    // Throwing away an afternoon of choices by accident has to be one key
    // away from being undone.
    editor.undo();
    QCOMPARE(editor.document().value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 52);
}

void TestStyleEditor::saysWhenThereIsNothingToReset() {
    StyleEditor editor;
    editor.setDocument(StyleEditor::firstLook());
    QSignalSpy kept(&editor, &StyleEditor::committed);

    QVERIFY(editor.isDefault());
    editor.resetAll();

    QCOMPARE(kept.count(), 0);
    QVERIFY(!editor.canUndo());
}

void TestStyleEditor::startsTheHistoryAgainForANewDocument() {
    StyleEditor editor;
    editor.setValue(kLyrics, QStringLiteral("fontSizePx"), 52);
    QVERIFY(editor.canUndo());

    StyleDocument opened = StyleDocument::defaults();
    QVERIFY(opened.setValue(kLyrics, QStringLiteral("linesAbove"), 1));
    editor.setDocument(opened);

    // Opening the editor is the start of an editing session, not a step
    // inside one: there is nothing behind what the application was using.
    QVERIFY(!editor.canUndo());
    QVERIFY(!editor.canRedo());
    QCOMPARE(editor.document(), opened);
}

void TestStyleEditor::takesAWholeThemeAsOneStep() {
    StyleEditor editor;

    StyleDocument theme = StyleDocument::defaults();
    theme.setName(QStringLiteral("Night sky"));
    QVERIFY(theme.setValue(kLyrics, QStringLiteral("fontSizePx"), 52));
    QVERIFY(theme.setValue(kLyrics, QStringLiteral("linesAbove"), 1));

    editor.applyTheme(theme);

    QCOMPARE(editor.document(), theme);
    QCOMPARE(editor.styleName(), QStringLiteral("Night sky"));

    // A preset tried and disliked is one undo away, however many properties
    // it changed.
    QVERIFY(editor.canUndo());
    editor.undo();
    QCOMPARE(editor.document(), StyleDocument::defaults());
}

void TestStyleEditor::keepsAThemeThatWasChosen() {
    StyleEditor editor;
    QSignalSpy kept(&editor, &StyleEditor::committed);
    QVERIFY(kept.isValid());

    StyleDocument theme = StyleDocument::defaults();
    QVERIFY(theme.setValue(kLyrics, QStringLiteral("fontSizePx"), 52));

    editor.applyTheme(theme);

    // Choosing a card is not a drag: there is nothing provisional about it.
    QCOMPARE(kept.count(), 1);
}

void TestStyleEditor::ignoresAThemeThatIsTheLookAlready() {
    StyleEditor editor;
    QSignalSpy kept(&editor, &StyleEditor::committed);
    QVERIFY(kept.isValid());

    editor.applyTheme(StyleDocument::defaults());

    // Nothing changed, so there is nothing to undo later.
    QCOMPARE(kept.count(), 0);
    QVERIFY(!editor.canUndo());
}

// The floating card and the single take their shade from the wallpaper and
// come blended; no other card does until asked to.
void TestStyleEditor::bringsTheFloatingCardBlended() {
    StyleEditor editor;
    const QString lyrics = QStringLiteral("lyrics");

    const QString blend = QStringLiteral("cardBlend");
    for (const QString& card : lw::style::styleSchema().layer(lyrics)->property(QStringLiteral("cardStyle"))->options) {
        editor.setValue(lyrics, QStringLiteral("cardStyle"), card);
        const bool comesBlended = card == QStringLiteral("float") || card == QStringLiteral("seven");
        QVERIFY2(editor.document().resolved(lyrics).value(blend).toBool() == comesBlended, qPrintable(card));

        // Switched the other way and put back, it is as it came.
        editor.setValue(lyrics, blend, !comesBlended);
        editor.resetValue(lyrics, blend);
        QVERIFY2(editor.document().resolved(lyrics).value(blend).toBool() == comesBlended, qPrintable(card));
    }

    editor.setValue(lyrics, QStringLiteral("cardStyle"), QStringLiteral("polaroid"));
    editor.setValue(lyrics, QStringLiteral("cardStyle"), QStringLiteral("float"));
    QCOMPARE(editor.document().resolved(lyrics).value(blend).toBool(), true);

    // And one undo takes both back.
    editor.undo();
    QCOMPARE(editor.document().resolved(lyrics).value(QStringLiteral("cardStyle")).toString(),
             QStringLiteral("polaroid"));
    QCOMPARE(editor.document().resolved(lyrics).value(QStringLiteral("cardBlend")).toBool(), false);
}

// The turntable and the glass slab are so wide that at the others' size they
// would cover the desktop: they come small, and reset to that.
void TestStyleEditor::bringsTheWideCardsSmall() {
    const QString card = QStringLiteral("cardStyle");
    const QString size = QStringLiteral("cardSize");

    for (const char* wide : {"vinyl", "glass"}) {
        StyleEditor editor;
        const auto sizeNow = [&] { return editor.document().resolved(kLyrics).value(size).toDouble(); };

        editor.setValue(kLyrics, card, QStringLiteral("polaroid"));
        QCOMPARE(sizeNow(), 0.5);
        editor.setValue(kLyrics, card, QString::fromUtf8(wide));
        QCOMPARE(sizeNow(), 0.3);
        QVERIFY(editor.wordsAreDefault());

        // Made larger, it stays so when it is chosen again.
        editor.setValue(kLyrics, size, 0.6);
        editor.setValue(kLyrics, card, QStringLiteral("polaroid"));
        QCOMPARE(sizeNow(), 0.5);
        editor.setValue(kLyrics, card, QString::fromUtf8(wide));
        QCOMPARE(sizeNow(), 0.6);

        // Put back, alone or with its section, it is as it came.
        editor.resetValue(kLyrics, size);
        QCOMPARE(sizeNow(), 0.3);
        editor.setValue(kLyrics, size, 0.6);
        editor.resetGroup(lw::style::styleSchema().layer(kLyrics)->property(size)->group);
        QCOMPARE(sizeNow(), 0.3);
        QCOMPARE(editor.document().value(kLyrics, card).toString(), QString::fromUtf8(wide));
    }
}

// A conversation is narrow and tall and a ring of words as wide as the screen:
// each comes with the room it was drawn for, and what was chosen for one of
// them is not carried over to the next.
void TestStyleEditor::bringsAStyleWithTheRoomItIsDrawnFor() {
    const QString style = QStringLiteral("lyricStyle");
    const QString width = QStringLiteral("widthFraction");
    const QString accent = QStringLiteral("accentColor");

    StyleEditor editor;
    const auto value = [&editor](const QString& key) { return editor.document().resolved(kLyrics).value(key); };
    const double usual = value(width).toDouble();
    const QString usualAccent = value(accent).toString();

    editor.setValue(kLyrics, style, QStringLiteral("messages"));
    QCOMPARE(value(width).toDouble(), 0.46);
    QCOMPARE(value(QStringLiteral("linesBelow")).toInt(), 8);
    QVERIFY(value(accent).toString() != usualAccent);
    QVERIFY(editor.wordsAreDefault());

    editor.setValue(kLyrics, width, 0.6);
    editor.setValue(kLyrics, style, QStringLiteral("carousel"));
    QCOMPARE(value(width).toDouble(), 0.85);

    // One that says nothing of its room has the usual one.
    editor.setValue(kLyrics, style, QStringLiteral("list"));
    QCOMPARE(value(width).toDouble(), usual);
    QCOMPARE(value(accent).toString(), usualAccent);

    // And the change made to the first is still its own.
    editor.setValue(kLyrics, style, QStringLiteral("messages"));
    QCOMPARE(value(width).toDouble(), 0.6);
    editor.resetValue(kLyrics, width);
    QCOMPARE(value(width).toDouble(), 0.46);
}

QTEST_GUILESS_MAIN(TestStyleEditor)

#include "tst_style_editor.moc"
