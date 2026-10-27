#include "app/style_editor.h"
#include "app/style_preview.h"
#include "app/theme_library.h"
#include "app/theme_model.h"
#include "style/style_document.h"
#include "view/theme_loader.h"

#include <QGuiApplication>
#include <QImage>
#include <QList>
#include <QObject>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>

#include <memory>

using lw::app::StyleEditor;
using lw::app::StylePreview;
using lw::app::ThemeLibrary;
using lw::app::ThemeModel;
using lw::style::StyleDocument;

namespace {

constexpr int kWindowWidth = 1180;
constexpr int kWindowHeight = 740;

constexpr int kScreenWidth = 1920;
constexpr int kScreenHeight = 1080;

// Everything the editor says while it is being built. QML is not checked by
// the compiler, and a binding that reads a property nothing offers is a
// warning at the moment it is drawn and nothing at all before then.
QStringList g_complaints;

void collect(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    Q_UNUSED(context)

    if (type == QtWarningMsg && message.contains(QLatin1String("qrc:/lw/"))) {
        g_complaints.append(message);
    }
}

// Every item of that name under this one.
//
// A list builds its rows inside itself without making them its children in
// the sense a search of the object tree means, so the tree is walked the way
// it is drawn instead.
void gather(QQuickItem* from, const QString& name, QList<QQuickItem*>& found) {
    if (from == nullptr) {
        return;
    }

    if (from->objectName() == name) {
        found.append(from);
    }

    for (QQuickItem* child : from->childItems()) {
        gather(child, name, found);
    }
}

[[nodiscard]] QList<QQuickItem*> itemsNamed(QQuickItem* from, const QString& name) {
    QList<QQuickItem*> found;
    gather(from, name, found);
    return found;
}

[[nodiscard]] QQuickItem* itemNamed(QQuickItem* from, const QString& name) {
    const QList<QQuickItem*> found = itemsNamed(from, name);
    return found.isEmpty() ? nullptr : found.first();
}

}  // namespace

// The style editor, built and drawn.
//
// Compiling the QML says nothing about whether a binding reads a property
// that exists, and the editor is a window somebody may not open for weeks.
// This builds the whole of it, draws it, and looks at what the cards ended
// up with: the themes panel is the one part where each item draws a document
// of its own rather than the one being edited.
class TestThemeCards : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void buildsTheWholeEditorWithoutComplaining();
    void showsTheThemesAsCards();
    void drawsTheRealViewOnEveryCard();
    void drawsEachCardWithItsOwnTheme();
    void saysWhichPanelIsOpenInTheList();
    void givesThePanelBackToTheControls();

private:
    void show();
    void draw();
    void openTheThemes(bool open);
    [[nodiscard]] QQuickItem* root() const;
    [[nodiscard]] QList<QQuickItem*> cards() const;

    std::unique_ptr<QTemporaryDir> m_directory;
    std::unique_ptr<lw::view::ThemeLoader> m_loader;
    std::unique_ptr<ThemeLibrary> m_library;
    std::unique_ptr<ThemeModel> m_themes;
    std::unique_ptr<StyleEditor> m_editor;
    std::unique_ptr<StylePreview> m_preview;
    std::unique_ptr<QQuickView> m_view;
};

void TestThemeCards::init() {
    g_complaints.clear();

    m_directory = std::make_unique<QTemporaryDir>();
    QVERIFY(m_directory->isValid());

    // The themes directory of the machine this runs on holds whatever
    // somebody saved there, so the presets are the only ones in sight.
    m_loader = std::make_unique<lw::view::ThemeLoader>();
    m_loader->setSearchPaths({m_directory->path()});

    m_library = std::make_unique<ThemeLibrary>(*m_loader, m_directory->path());
    m_themes = std::make_unique<ThemeModel>(*m_library);
    m_themes->refresh();

    m_editor = std::make_unique<StyleEditor>();
    m_preview = std::make_unique<StylePreview>();
    m_preview->setScreenSize(QSize(kScreenWidth, kScreenHeight));
}

void TestThemeCards::cleanup() {
    m_view.reset();
    m_preview.reset();
    m_editor.reset();
    m_themes.reset();
    m_library.reset();
    m_loader.reset();
    m_directory.reset();
}

void TestThemeCards::show() {
    m_view = std::make_unique<QQuickView>();

    m_view->rootContext()->setContextProperty(QStringLiteral("editor"), m_editor.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("preview"), m_preview.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("themes"), m_themes.get());

    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    m_view->resize(kWindowWidth, kWindowHeight);
    m_view->setSource(QUrl(QStringLiteral("qrc:/lw/app/StyleEditorWindow.qml")));

    QVERIFY2(
        m_view->status() != QQuickView::Error,
        qPrintable(m_view->errors().isEmpty() ? QString{} : m_view->errors().first().toString()));

    m_view->show();
    draw();
}

// A binding is only worked out when something asks for it, and nothing asks
// until there is a frame to draw. More than one frame, because a list only
// builds the rows that fit in it and only knows how big it is once whatever
// it is inside has been laid out.
void TestThemeCards::draw() {
    for (int frame = 0; frame < 3; ++frame) {
        const QImage drawn = m_view->grabWindow();
        QVERIFY(!drawn.isNull());
        QTest::qWait(60);
    }
}

void TestThemeCards::openTheThemes(bool open) {
    QVERIFY(root() != nullptr);
    root()->setProperty("themesOpen", open);
    draw();
}

QQuickItem* TestThemeCards::root() const {
    return m_view == nullptr ? nullptr : m_view->rootObject();
}

QList<QQuickItem*> TestThemeCards::cards() const {
    return itemsNamed(root(), QStringLiteral("themeCard"));
}

void TestThemeCards::buildsTheWholeEditorWithoutComplaining() {
    show();

    // Both panels, because each is built the first time it is asked for.
    openTheThemes(true);
    openTheThemes(false);

    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestThemeCards::showsTheThemesAsCards() {
    show();
    openTheThemes(true);

    QVERIFY(itemNamed(root(), QStringLiteral("themePanel")) != nullptr);

    QStringList everyTheme;
    for (int row = 0; row < m_themes->rowCount(); ++row) {
        everyTheme.append(m_themes->data(m_themes->index(row, 0), ThemeModel::NameRole).toString());
    }

    QStringList shown;
    for (QQuickItem* card : cards()) {
        shown.append(card->property("name").toString());
    }

    // A list builds the rows that fit and leaves the rest until they are
    // scrolled to, so what is asked here is that every card it did build is
    // a theme, and that the first theme is among them.
    QVERIFY(!shown.isEmpty());
    QVERIFY(shown.size() <= everyTheme.size());

    for (const QString& name : shown) {
        QVERIFY2(everyTheme.contains(name), qPrintable(name));
    }

    QVERIFY2(shown.contains(everyTheme.first()), qPrintable(shown.join(QLatin1Char(','))));
}

void TestThemeCards::drawsTheRealViewOnEveryCard() {
    show();
    openTheThemes(true);

    QVERIFY(!cards().isEmpty());

    for (QQuickItem* card : cards()) {
        // The real view, not a picture of one: the box the words live in is
        // part of the view and nothing else would have it.
        QVERIFY2(itemNamed(card, QStringLiteral("lyricsBox")) != nullptr,
                 qPrintable(card->property("name").toString()));
    }
}

void TestThemeCards::drawsEachCardWithItsOwnTheme() {
    show();
    openTheThemes(true);

    QVERIFY(!cards().isEmpty());

    bool seen = false;
    for (QQuickItem* card : cards()) {
        if (card->property("name").toString() != QStringLiteral("Cinema")) {
            continue;
        }

        QQuickItem* loader = itemNamed(card, QStringLiteral("cardView"));
        QVERIFY(loader != nullptr);

        auto* drawn = loader->property("item").value<QQuickItem*>();
        QVERIFY(drawn != nullptr);

        // Each card draws the theme it stands for rather than the look being
        // edited, which is the whole reason a card is worth looking at.
        QCOMPARE(drawn->property("words").toMap().value(QStringLiteral("fontSizePx")).toInt(), 44);
        seen = true;
    }

    QVERIFY2(seen, "no card for the Cinema preset");
}

void TestThemeCards::saysWhichPanelIsOpenInTheList() {
    show();
    openTheThemes(true);

    const QList<QQuickItem*> rows = itemsNamed(root(), QStringLiteral("categoryRow"));
    QVERIFY(!rows.isEmpty());

    // One row is marked, and while the themes are open it is theirs.
    QStringList marked;
    for (QQuickItem* row : rows) {
        if (row->property("current").toBool()) {
            marked.append(row->property("label").toString());
        }
    }

    QCOMPARE(marked.size(), 1);
    QCOMPARE(marked.first(), QStringLiteral("Themes"));
}

void TestThemeCards::givesThePanelBackToTheControls() {
    show();
    openTheThemes(true);
    openTheThemes(false);

    QTRY_VERIFY(itemNamed(root(), QStringLiteral("themePanel")) == nullptr);
    QTRY_VERIFY(itemNamed(root(), QStringLiteral("propertyPanel")) != nullptr);
}

// Not QTEST_MAIN: the renderer has to be chosen before any window exists, and
// the software one draws without a graphics device.
int main(int argc, char* argv[]) {
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    QGuiApplication app(argc, argv);
    QGuiApplication::setAttribute(Qt::AA_Use96Dpi, true);

    qInstallMessageHandler(collect);

    TestThemeCards test;
    const int result = QTest::qExec(&test, argc, argv);

    qInstallMessageHandler(nullptr);
    return result;
}

#include "tst_theme_cards.moc"
