#include "app/lyric_style_model.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "style/style_model.h"

#include <QAbstractItemModel>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QVariant>

using lw::app::LyricStyleModel;
using lw::style::StyleDocument;
using lw::style::StyleModel;
using lw::style::styleSchema;

namespace {

const QString kLyrics = QStringLiteral("lyrics");
const QString kStyleKey = QStringLiteral("lyricStyle");

[[nodiscard]] QStringList idsFromSchema() {
    const lw::style::LayerSchema* layer =
        styleSchema().layer(QString::fromUtf8(lw::style::kLyricsLayerId));
    const lw::style::PropertySpec* spec = layer == nullptr ? nullptr : layer->property(kStyleKey);
    QStringList ids = spec == nullptr ? QStringList{} : spec->options;
    // Having none has no card: there would be nothing on it.
    ids.removeAll(QStringLiteral("none"));
    return ids;
}

[[nodiscard]] QString roleOf(const QAbstractItemModel& model, int row, int role) {
    return model.index(row, 0).data(role).toString();
}

}  // namespace

// The cards for the ways the words can be shown.
//
// The list comes from the schema, so a style added there has a card without
// anything in the editor being touched. That is the thing worth testing: the
// rest is a view drawing a document.
class TestLyricStyleModel : public QObject {
    Q_OBJECT

private slots:
    void offersACardForEveryStyleTheSchemaHas();
    void callsEachStyleSomethingAPersonCanRead();
    void marksTheStyleTheLookUses();
    void drawsTheLookBeingEditedInEveryStyle();
    void saysWhichStyleARowIs();
    void drawsOverAPictureOnlyWhatShowsWhatIsBehindIt();
    void marksTheStylesThatFollowTheWords();
    void marksNoStyleThatGoesByTheLine();
};

void TestLyricStyleModel::offersACardForEveryStyleTheSchemaHas() {
    const LyricStyleModel model;

    const QStringList ids = idsFromSchema();
    QVERIFY(!ids.isEmpty());
    QCOMPARE(model.rowCount(), static_cast<int>(ids.size()));

    for (int row = 0; row < model.rowCount(); ++row) {
        QCOMPARE(roleOf(model, row, LyricStyleModel::IdRole), ids.at(row));
    }
}

void TestLyricStyleModel::callsEachStyleSomethingAPersonCanRead() {
    const LyricStyleModel model;

    for (int row = 0; row < model.rowCount(); ++row) {
        const QString name = roleOf(model, row, LyricStyleModel::NameRole);

        QVERIFY2(!name.isEmpty(), qPrintable(roleOf(model, row, LyricStyleModel::IdRole)));
        QVERIFY2(name.at(0).isUpper(), qPrintable(name));
    }
}

void TestLyricStyleModel::marksTheStyleTheLookUses() {
    LyricStyleModel model;

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, kStyleKey, QStringLiteral("karaoke")));
    model.setCurrentDocument(document);

    int marked = 0;
    for (int row = 0; row < model.rowCount(); ++row) {
        if (model.index(row, 0).data(LyricStyleModel::IsCurrentRole).toBool()) {
            ++marked;
            QCOMPARE(roleOf(model, row, LyricStyleModel::IdRole), QStringLiteral("karaoke"));
        }
    }

    QCOMPARE(marked, 1);
}

void TestLyricStyleModel::drawsTheLookBeingEditedInEveryStyle() {
    LyricStyleModel model;

    // Something about the look that is nobody's default, so that a card
    // drawing the document rather than a sample can be told apart.
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(kLyrics, QStringLiteral("fontSizePx"), 61));
    model.setCurrentDocument(document);

    for (int row = 0; row < model.rowCount(); ++row) {
        auto* look = model.index(row, 0).data(LyricStyleModel::LookRole).value<StyleModel*>();
        QVERIFY(look != nullptr);

        // The user's own look, in this row's style.
        QCOMPARE(look->value(kLyrics, QStringLiteral("fontSizePx")).toInt(), 61);
        QCOMPARE(look->value(kLyrics, kStyleKey).toString(),
                 roleOf(model, row, LyricStyleModel::IdRole));
    }
}

void TestLyricStyleModel::saysWhichStyleARowIs() {
    const LyricStyleModel model;

    // What the panel applies when a card is clicked.
    QCOMPARE(model.idAt(0), roleOf(model, 0, LyricStyleModel::IdRole));
    QVERIFY(model.idAt(-1).isEmpty());
    QVERIFY(model.idAt(model.rowCount()).isEmpty());
}

void TestLyricStyleModel::drawsOverAPictureOnlyWhatShowsWhatIsBehindIt() {
    const LyricStyleModel model;

    QStringList over;
    QStringList keys;
    for (int row = 0; row < model.rowCount(); ++row) {
        if (model.index(row, 0).data(LyricStyleModel::ShowsBehindRole).toBool()) {
            over.append(roleOf(model, row, LyricStyleModel::IdRole));
        }
        keys.append(roleOf(model, row, LyricStyleModel::PreviewKeyRole));
    }
    over.sort();
    QCOMPARE(over, QStringList({QStringLiteral("cutout"), QStringLiteral("inverted")}));
    QCOMPARE(keys.removeDuplicates(), 0);
}

// A card for the words to sit in is never marked: how it shows a line is its
// own business.
void TestLyricStyleModel::marksTheStylesThatFollowTheWords() {
    const LyricStyleModel model;
    int marked = 0;
    for (int row = 0; row < model.rowCount(); ++row) {
        const bool follows = model.index(row, 0).data(LyricStyleModel::FollowsWordsRole).toBool();
        QCOMPARE(follows, lw::style::lyricStyleFollowsWords(roleOf(model, row, LyricStyleModel::IdRole)));
        marked += follows ? 1 : 0;
    }
    QVERIFY(marked > 0);
    QVERIFY(marked < model.rowCount());

    const LyricStyleModel cards(QStringLiteral("cardStyle"));
    for (int row = 0; row < cards.rowCount(); ++row) {
        QVERIFY(!cards.index(row, 0).data(LyricStyleModel::FollowsWordsRole).toBool());
    }
}

// Nor is one that has been told to go by the line, for as long as it is.
void TestLyricStyleModel::marksNoStyleThatGoesByTheLine() {
    const QString told = QStringLiteral("swell");
    bool byWord = false;
    LyricStyleModel model;
    model.setChooser([&](const QString& key, const QString& id) {
        lw::style::StyleDocument document = lw::style::StyleDocument::defaults();
        document.setValue(QString::fromUtf8(lw::style::kLyricsLayerId), key, id);
        document.setValue(QString::fromUtf8(lw::style::kLyricsLayerId), QStringLiteral("wordByWord"),
                          byWord || id != told);
        return document;
    });
    const auto follows = [&](int row) {
        return model.index(row, 0).data(LyricStyleModel::FollowsWordsRole).toBool();
    };
    for (int row = 0; row < model.rowCount(); ++row) {
        const QString id = roleOf(model, row, LyricStyleModel::IdRole);
        QVERIFY2(follows(row) == (id != told && lw::style::lyricStyleFollowsWords(id)), qPrintable(id));
    }

    byWord = true;
    lw::style::StyleDocument changed = lw::style::StyleDocument::defaults();
    changed.setValue(QString::fromUtf8(lw::style::kLyricsLayerId), QStringLiteral("lyricStyle"), told);
    model.setCurrentDocument(changed);
    for (int row = 0; row < model.rowCount(); ++row) {
        const QString id = roleOf(model, row, LyricStyleModel::IdRole);
        QVERIFY2(follows(row) == lw::style::lyricStyleFollowsWords(id), qPrintable(id));
    }
}

QTEST_MAIN(TestLyricStyleModel)
#include "tst_lyric_style_model.moc"
