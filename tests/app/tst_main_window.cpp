#include "app/desktop_icon_model.h"
#include "app/lyric_style_model.h"
#include "app/main_window.h"
#include "app/screen_window.h"
#include "app/settings.h"
#include "app/settings_page.h"
#include "app/share_picture.h"
#include "app/share_window.h"
#include "app/style_editor.h"
#include "app/style_preview.h"
#include "app/theme_library.h"
#include "app/theme_model.h"
#include "platform/i_global_hotkey.h"
#include "state/lyrics_state_publisher.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"
#include "view/theme_loader.h"

#include <QColor>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QSet>
#include <QSignalSpy>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QUrl>
#include <QWheelEvent>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <memory>

using lw::app::DesktopIconModel;
using lw::app::LyricStyleModel;
using lw::app::ScreenWindow;
using lw::app::Settings;
using lw::app::SettingsPage;
using lw::app::ShareWindow;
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

// Everything the window says while it is being built.
//
// QML is not checked by the compiler, and a binding that reads a property
// nothing offers is a warning at the moment it is drawn and nothing at all
// before then.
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

// The window, built and drawn.
//
// Compiling the QML says nothing about whether a binding reads a property
// that exists, and this is a window somebody may not open for weeks. It is
// also the one window there is, so every section a person can reach is
// reached here.
class TestMainWindow : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void buildsEverySectionWithoutComplaining();
    void offersTheLookAndTheSettingsInOneList();

    void showsTheThemesAsCards();
    void drawsTheRealViewOnEveryCard();
    void drawsEachCardWithItsOwnTheme();

    void opensTheSettingsOfWhateverIsPressedOnThePreview();
    void dragsTheHeartOnThePreview();
    void stacksTheThemeFromThePreview();
    void deletesWhatIsPressedOnThePreview();
    void deletesWithTheKeyWhatTheOpenSectionIsAbout();
    void resetsEverythingOnlyWhenAskedTwice();
    void emptiesTheCacheOnlyWhenAskedTwice();
    void offersANewerVersionWhereThereIsOne();
    void pausesBehindWindowsOnlyWhenAsked();
    void saysWhichSectionIsOpenInTheList();
    void putsThePreviewAwayForASettingsPage();
    void stopsThePlaceholderSongWhileASettingIsShowing();
    void takesWhatIsChosenAwayWithOneButton();
    void staysInItsSectionWhenTheThemeGoes();
    void turnsAPlayerOffAndOn();

    void offersTheScreensAndShowsTheOneChosen();
    void offersColoursForTheScreensThatHaveThem();
    void offersSetsOfColoursForTheNewerScreens();
    void letsEveryScreenGoByTheLine();
    void letsALyricStyleGoByTheLine();
    void takesOnlyAKeyThatCanBeSpared();
    void makesAPictureOfWhatIsInFront();

    void isNeverLargerThanTheDisplay();
    void keepsNothingInMemoryOnceItIsClosed();
    void showsABarWhereverThereIsMoreThanFits();
    void leavesTheWheelToThePage();
    void answersTheKeyboard();
    void namesEverythingThatCanBePressed();
    void undoesOnlyWhatIsInSight();
    void callsADisplayByWhatTellsItApart();
    void showsWhoseWorkIsInHere();
    void drawsAThemeInTheGalleryWithoutTheSong();
    void drawsAThemeInTheGalleryWithoutTheWallpaper();
    void putsThePictureAwayWhileTheCardMoves();

    void showsTheWelcomeOnAFirstRun();
    void showsNoWelcomeOnceItIsAnswered();

private:
    void show();
    void draw();
    void openSection(const QString& section);
    void showAllThree();
    void press(const char* name);
    [[nodiscard]] QStringList everySection() const;
    [[nodiscard]] QQuickItem* root() const;
    [[nodiscard]] QList<QQuickItem*> cards() const;

    std::unique_ptr<QTemporaryDir> m_directory;
    std::unique_ptr<lw::view::ThemeLoader> m_loader;
    std::unique_ptr<ThemeLibrary> m_library;
    std::unique_ptr<ThemeModel> m_themes;
    std::unique_ptr<LyricStyleModel> m_lyricStyles;
    std::unique_ptr<LyricStyleModel> m_cardStyles;
    std::unique_ptr<StyleEditor> m_editor;
    std::unique_ptr<StylePreview> m_preview;
    std::unique_ptr<Settings> m_settings;
    std::unique_ptr<SettingsPage> m_page;
    std::unique_ptr<DesktopIconModel> m_icons;
    std::unique_ptr<ScreenWindow> m_screens;
    lw::state::LyricsStatePublisher m_live;
    std::unique_ptr<ShareWindow> m_share;
    std::unique_ptr<QQuickView> m_view;
};

void TestMainWindow::init() {
    // Here and not before the tests are started, which puts a handler of their own there.
    qInstallMessageHandler(collect);
    g_complaints.clear();

    // The gallery keeps its pictures between runs; a test starts with none,
    // so every card has to draw itself to get one.
    QStandardPaths::setTestModeEnabled(true);
    QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
         + QStringLiteral("/previews"))
        .removeRecursively();

    m_directory = std::make_unique<QTemporaryDir>();
    QVERIFY(m_directory->isValid());

    // The themes directory of the machine this runs on holds whatever
    // somebody saved there, so the presets are the only ones in sight.
    m_loader = std::make_unique<lw::view::ThemeLoader>();
    m_loader->setSearchPaths({m_directory->path()});

    m_library = std::make_unique<ThemeLibrary>(*m_loader, m_directory->path());
    m_themes = std::make_unique<ThemeModel>(*m_library);
    m_themes->refresh();

    m_lyricStyles = std::make_unique<LyricStyleModel>();
    m_cardStyles = std::make_unique<LyricStyleModel>(QStringLiteral("cardStyle"));

    m_editor = std::make_unique<StyleEditor>();
    m_preview = std::make_unique<StylePreview>();
    m_preview->setScreenSize(QSize(kScreenWidth, kScreenHeight));

    m_settings = std::make_unique<Settings>();
    QVERIFY(m_settings->load(QDir(m_directory->path()).filePath(QStringLiteral("settings.json"))));

    // The welcome is in the way of everything else, so it is answered first
    // and asked for again by the one test that is about it.
    m_settings->setFirstRunComplete(true);

    m_page = std::make_unique<SettingsPage>(*m_settings, nullptr);

    // The icons of a desktop that does not exist here. The rows are what
    // the preview binds to, and an empty set is as real an answer as any.
    m_icons = std::make_unique<DesktopIconModel>();

    // With no key: one pressed while the tests run is nobody's business here.
    m_screens = std::make_unique<ScreenWindow>(*m_preview->lyrics(), *m_settings, nullptr);
    m_share = std::make_unique<ShareWindow>(m_live, *m_settings, nullptr);
}

void TestMainWindow::cleanup() {
    m_view.reset();
    m_share.reset();
    m_screens.reset();
    m_icons.reset();
    m_page.reset();
    m_settings.reset();
    m_preview.reset();
    m_editor.reset();
    m_cardStyles.reset();
    m_lyricStyles.reset();
    m_themes.reset();
    m_library.reset();
    m_loader.reset();
    m_directory.reset();
}

void TestMainWindow::show() {
    m_view = std::make_unique<QQuickView>();

    m_view->rootContext()->setContextProperty(QStringLiteral("editor"), m_editor.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("preview"), m_preview.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("themes"), m_themes.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("lyricStyles"), m_lyricStyles.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("cardStyles"), m_cardStyles.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("settings"), m_settings.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("machine"), m_page.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("desktopIcons"), m_icons.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("screenShow"), m_screens.get());
    m_view->rootContext()->setContextProperty(QStringLiteral("share"), m_share.get());

    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    m_view->resize(kWindowWidth, kWindowHeight);
    m_view->setSource(QUrl(QStringLiteral("qrc:/lw/app/MainWindow.qml")));

    QVERIFY2(
        m_view->status() != QQuickView::Error,
        qPrintable(m_view->errors().isEmpty() ? QString{} : m_view->errors().first().toString()));

    m_view->show();
    draw();
}

// A binding is only worked out when something asks for it, and nothing asks
// until there is a frame to draw. More than one frame, because a list only
// builds the rows that fit in it and only knows how big it is once whatever
// it is inside has been laid out, and because the rows fade from one to the
// other.
void TestMainWindow::draw() {
    for (int frame = 0; frame < 3; ++frame) {
        const QImage drawn = m_view->grabWindow();
        QVERIFY(!drawn.isNull());
        QTest::qWait(60);
    }
}

void TestMainWindow::openSection(const QString& section) {
    QVERIFY(root() != nullptr);
    root()->setProperty("section", section);
    draw();
}

// The button of this name, with the mouse.
void TestMainWindow::press(const char* name) {
    QQuickItem* button = itemNamed(root(), QString::fromLatin1(name));
    QVERIFY2(button != nullptr && button->isVisible(), name);

    // A settings page may be longer than the window. The button is gone to
    // first, as somebody looking for it would.
    for (QQuickItem* item = button->parentItem(); item != nullptr; item = item->parentItem()) {
        if (item->inherits("QQuickFlickable")) {
            const qreal below = button->mapToItem(item, QPointF(0, button->height())).y() - item->height();
            if (below > 0) {
                item->setProperty("contentY", item->property("contentY").toReal() + below);
            }
            break;
        }
    }

    QTest::mouseClick(m_view.get(), Qt::LeftButton, Qt::NoModifier,
                      button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint());
    draw();
}

// Every section the list offers: the themes, the schema's groups, and the
// settings pages.
QStringList TestMainWindow::everySection() const {
    QStringList sections{QStringLiteral("themes"), QStringLiteral("cards"), QStringLiteral("screens")};

    for (const QVariant& group : m_editor->categories()) {
        sections.append(group.toMap().value(QStringLiteral("id")).toString());
    }

    const QVariantList pages = root()->property("settingsSections").toList();
    for (const QVariant& page : pages) {
        sections.append(page.toMap().value(QStringLiteral("id")).toString());
    }

    return sections;
}

QQuickItem* TestMainWindow::root() const {
    return m_view == nullptr ? nullptr : m_view->rootObject();
}

QList<QQuickItem*> TestMainWindow::cards() const {
    return itemsNamed(root(), QStringLiteral("themeCard"));
}

void TestMainWindow::buildsEverySectionWithoutComplaining() {
    show();

    const QStringList sections = everySection();
    QVERIFY(sections.size() > 10);

    for (const QString& section : sections) {
        openSection(section);
        QVERIFY2(g_complaints.isEmpty(),
                 qPrintable(section + QLatin1String(": ") + g_complaints.join(QLatin1Char('\n'))));
    }
}

void TestMainWindow::offersTheLookAndTheSettingsInOneList() {
    show();

    // The words' own section: the default theme has no scene to change, so
    // the themes' section has no settings to offer until one is chosen.
    openSection(QStringLiteral("lyricStyle"));

    QStringList rows;
    for (QQuickItem* row : itemsNamed(root(), QStringLiteral("categoryRow"))) {
        rows.append(row->property("label").toString());
    }

    // One list, both kinds of thing: a person looking for the notifications
    // has one place to look rather than two windows to guess between.
    QVERIFY(rows.contains(QStringLiteral("Themes")));
    QVERIFY(rows.contains(QStringLiteral("Colours")));
    QVERIFY(rows.contains(QStringLiteral("Notifications")));
    QVERIFY(rows.contains(QStringLiteral("General")));
}

void TestMainWindow::showsTheThemesAsCards() {
    show();
    openSection(QStringLiteral("themes"));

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

void TestMainWindow::drawsTheRealViewOnEveryCard() {
    show();

    // The themes ship with pictures: every card shows one at once, and none
    // of them starts its theme to make one.
    openSection(QStringLiteral("themes"));
    QVERIFY(!cards().isEmpty());

    for (QQuickItem* card : cards()) {
        QVERIFY2(card->property("snapshot").toUrl().scheme() == QStringLiteral("qrc"),
                 qPrintable(card->property("name").toString()));
    }
    QTest::qWait(1500);
    for (QQuickItem* card : cards()) {
        QVERIFY2(itemNamed(card, QStringLiteral("lyricsBox")) == nullptr,
                 qPrintable(card->property("name").toString()));
    }

    // A lyric style is the user's own words in their own look, so it has no
    // picture shipped: its card draws the real view -- the box the words
    // live in is part of it and nothing else would have it -- long enough
    // to keep a picture of it, and then lets it go.
    openSection(QStringLiteral("lyricStyle"));
    const QList<QQuickItem*> styles = itemsNamed(root(), QStringLiteral("lyricStyleCard"));
    QVERIFY(!styles.isEmpty());

    QQuickItem* card = styles.first();
    QTRY_VERIFY_WITH_TIMEOUT(itemNamed(card, QStringLiteral("lyricsBox")) != nullptr, 5000);
    QTRY_VERIFY_WITH_TIMEOUT(!card->property("snapshot").toUrl().isEmpty(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(itemNamed(card, QStringLiteral("lyricsBox")) == nullptr, 5000);

    // And the picture is kept on disk, so the next time the gallery opens
    // it is shown without the look being started at all.
    const QDir kept(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                    + QStringLiteral("/previews"));
    QTRY_VERIFY_WITH_TIMEOUT(!kept.entryList({QStringLiteral("*.png")}, QDir::Files).isEmpty(),
                             5000);
}

void TestMainWindow::drawsEachCardWithItsOwnTheme() {
    show();
    openSection(QStringLiteral("themes"));

    QVERIFY(!cards().isEmpty());

    bool seen = false;
    for (QQuickItem* card : cards()) {
        if (card->property("name").toString() != QStringLiteral("Silk")) {
            continue;
        }

        QQuickItem* loader = itemNamed(card, QStringLiteral("cardView"));
        QVERIFY(loader != nullptr);

        // Drawn live only when asked to be, as the mouse over it does.
        card->setProperty("capturing", true);
        QTRY_VERIFY_WITH_TIMEOUT(loader->property("item").value<QQuickItem*>() != nullptr, 10000);
        auto* drawn = loader->property("item").value<QQuickItem*>();

        // Each card draws the theme it stands for rather than the look being
        // edited, and only its scene: the words are chosen apart.
        QVERIFY(!drawn->property("words").toMap().value(QStringLiteral("enabled")).toBool());
        seen = true;
    }

    QVERIFY2(seen, "no card for the Silk preset");
}

void TestMainWindow::opensTheSettingsOfWhateverIsPressedOnThePreview() {
    lw::style::StyleDocument document = lw::style::StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kSpectrumType)).isEmpty());
    m_editor->setDocument(document);
    show();
    openSection(QStringLiteral("lyricStyle"));
    QCOMPARE(m_editor->scope(), QStringLiteral("words"));

    QQuickItem* area = itemNamed(root(), QStringLiteral("previewArea"));
    QVERIFY(area != nullptr);
    QQuickItem* box = nullptr;
    QTRY_VERIFY((box = itemNamed(area->parentItem(), QStringLiteral("lyricsBox"))) != nullptr);

    // Away from the words: the theme's.
    QTest::mouseClick(m_view.get(), Qt::LeftButton, Qt::NoModifier,
                      area->mapToScene(QPointF(6, 6)).toPoint());
    QCOMPARE(root()->property("main").toString(), QStringLiteral("themes"));
    QCOMPARE(m_editor->scope(), QStringLiteral("scene"));
    QVERIFY(root()->property("looking").toBool());

    // And on them: their own again.
    QTest::mouseClick(m_view.get(), Qt::LeftButton, Qt::NoModifier,
                      box->mapToScene(QPointF(box->width() / 2, box->height() / 2)).toPoint());
    QCOMPARE(root()->property("main").toString(), QStringLiteral("lyrics"));
    QCOMPARE(m_editor->scope(), QStringLiteral("words"));
    QVERIFY(g_complaints.isEmpty());
}

void TestMainWindow::dragsTheHeartOnThePreview() {
    lw::style::StyleDocument document = lw::style::StyleDocument::defaults();
    const QString heart = document.addElement(QString::fromUtf8(lw::style::kPixelHeartType));
    document.setValue(heart, QStringLiteral("x"), 0.2);
    document.setValue(heart, QStringLiteral("y"), 0.2);
    m_editor->setDocument(document);
    show();

    QQuickItem* handle = nullptr;
    QTRY_VERIFY((handle = itemNamed(root(), QStringLiteral("sceneHandle"))) != nullptr);
    const QPoint from = handle->mapToScene(QPointF(handle->width() / 2, handle->height() / 2)).toPoint();
    QTest::mousePress(m_view.get(), Qt::LeftButton, Qt::NoModifier, from);
    QTest::mouseMove(m_view.get(), from + QPoint(30, 10));
    QTest::mouseMove(m_view.get(), from + QPoint(60, 20));
    QTest::mouseRelease(m_view.get(), Qt::LeftButton, Qt::NoModifier, from + QPoint(60, 20));

    QVERIFY(m_editor->document().value(heart, QStringLiteral("x")).toDouble() > 0.22);
    QVERIFY(m_editor->document().value(heart, QStringLiteral("y")).toDouble() > 0.21);
    QCOMPARE(root()->property("main").toString(), QStringLiteral("themes"));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::stacksTheThemeFromThePreview() {
    lw::style::StyleDocument document = lw::style::StyleDocument::defaults();
    const QString heart = document.addElement(QString::fromUtf8(lw::style::kPixelHeartType));
    document.setValue(heart, QStringLiteral("x"), 0.2);
    document.setValue(heart, QStringLiteral("y"), 0.2);
    m_editor->setDocument(document);
    show();

    const auto stacking = [&] { return m_editor->document().value(heart, QStringLiteral("stacking")).toString(); };
    QCOMPARE(stacking(), QStringLiteral("back"));

    QQuickItem* handle = nullptr;
    QTRY_VERIFY((handle = itemNamed(root(), QStringLiteral("sceneHandle"))) != nullptr);
    QTest::mouseClick(m_view.get(), Qt::RightButton, Qt::NoModifier,
                      handle->mapToScene(QPointF(handle->width() / 2, handle->height() / 2)).toPoint());
    draw();

    QQuickItem* row = nullptr;
    QTRY_VERIFY((row = itemNamed(m_view->contentItem(), QStringLiteral("stacking:front"))) != nullptr);
    QTest::mouseClick(m_view.get(), Qt::LeftButton, Qt::NoModifier,
                      row->mapToScene(QPointF(row->width() / 2, row->height() / 2)).toPoint());
    QCOMPARE(stacking(), QStringLiteral("front"));

    m_editor->undo();
    QCOMPARE(stacking(), QStringLiteral("back"));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

// All three of them on the wallpaper, and the themes wired as the application has them.
void TestMainWindow::showAllThree() {
    lw::style::StyleDocument document = lw::style::StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kSpectrumType)).isEmpty());
    QVERIFY(document.setValue(QString::fromUtf8(lw::style::kLyricsLayerId), QStringLiteral("cardStyle"),
                              QStringLiteral("polaroid")));
    connect(m_themes.get(), &ThemeModel::chosen, m_editor.get(), &StyleEditor::applyTheme);
    const auto follow = [this] { m_themes->setCurrentDocument(m_editor->document()); };
    connect(m_editor.get(), &StyleEditor::documentChanged, m_themes.get(), follow);
    m_editor->setDocument(document);
    follow();
    show();
    QVERIFY(m_editor->hasLyricStyle() && m_editor->hasCard() && m_editor->hasScene());
}

void TestMainWindow::deletesWhatIsPressedOnThePreview() {
    showAllThree();
    openSection(QStringLiteral("lyricStyle"));
    QQuickItem* area = itemNamed(root(), QStringLiteral("previewArea"));
    QVERIFY(area != nullptr);

    const auto ask = [&](const QPointF& at) {
        QTest::mouseClick(m_view.get(), Qt::RightButton, Qt::NoModifier, area->mapToScene(at).toPoint());
        draw();
    };
    const auto press = [&]() -> QString {
        QQuickItem* row = itemNamed(m_view->contentItem(), QStringLiteral("deleteThing"));
        if (row == nullptr || !row->isVisible()) {
            return {};
        }
        const QString said = row->property("says").toString();
        QTest::mouseClick(m_view.get(), Qt::LeftButton, Qt::NoModifier,
                          row->mapToScene(QPointF(row->width() / 2, row->height() / 2)).toPoint());
        draw();
        return said;
    };
    const auto middleOfTheBox = [&] {
        QQuickItem* box = itemNamed(area->parentItem(), QStringLiteral("lyricsBox"));
        return area->mapFromItem(box, QPointF(box->width() / 2, box->height() / 2));
    };

    // Pressed on the words in the card, it is the card: they have no life without it.
    // The words of the wallpaper are another thing, and there again.
    ask(middleOfTheBox());
    QCOMPARE(press(), QStringLiteral("Delete card"));
    QVERIFY(!m_editor->hasCard());
    QVERIFY(m_editor->hasLyricStyle());
    QVERIFY(m_editor->hasScene());

    ask(middleOfTheBox());
    QCOMPARE(press(), QStringLiteral("Delete lyrics"));
    QVERIFY(!m_editor->hasLyricStyle());
    QVERIFY(m_editor->hasScene());

    ask({6, 6});
    QCOMPARE(press(), QStringLiteral("Delete theme"));
    QVERIFY(!m_editor->hasScene());

    // Nothing left to press on.
    ask({6, 6});
    QCOMPARE(press(), QString{});

    // A step each, and all of them back.
    m_editor->undo();
    QVERIFY(m_editor->hasScene());
    m_editor->undo();
    QVERIFY(m_editor->hasLyricStyle());
    m_editor->undo();
    QVERIFY(m_editor->hasCard());
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::deletesWithTheKeyWhatTheOpenSectionIsAbout() {
    showAllThree();
    m_view->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_view.get()));
    const auto key = [&] {
        QTest::keyClick(m_view.get(), Qt::Key_Delete);
        draw();
    };

    // Not where none of them is in sight.
    for (const char* section : {"general", "screens"}) {
        openSection(QString::fromLatin1(section));
        key();
        QVERIFY(m_editor->hasLyricStyle() && m_editor->hasCard() && m_editor->hasScene());
    }

    // Pressed on the card, which opens its section: it is the one.
    openSection(QStringLiteral("lyricStyle"));
    QQuickItem* area = itemNamed(root(), QStringLiteral("previewArea"));
    QVERIFY(area != nullptr);
    QQuickItem* box = itemNamed(area->parentItem(), QStringLiteral("lyricsBox"));
    QVERIFY(box != nullptr);
    QTest::mouseClick(m_view.get(), Qt::LeftButton, Qt::NoModifier,
                      box->mapToScene(QPointF(box->width() / 2, box->height() / 2)).toPoint());
    draw();
    QCOMPARE(root()->property("main").toString(), QStringLiteral("cards"));
    key();
    QVERIFY(!m_editor->hasCard());
    QVERIFY(m_editor->hasLyricStyle() && m_editor->hasScene());
    // With none of them left the key does nothing more.
    key();
    QVERIFY(m_editor->hasLyricStyle() && m_editor->hasScene());

    // Pressed with the menu up, it is about the thing the menu is for.
    openSection(QStringLiteral("lyricStyle"));
    QTest::mouseClick(m_view.get(), Qt::RightButton, Qt::NoModifier,
                      area->mapToScene(QPointF(6, 6)).toPoint());
    draw();
    key();
    QVERIFY(!m_editor->hasScene());
    QVERIFY(m_editor->hasLyricStyle());

    // In a field it is the letter after the cursor.
    openSection(QStringLiteral("text"));
    QQuickItem* field = nullptr;
    QList<QQuickItem*> left{root()};
    while (!left.isEmpty() && field == nullptr) {
        QQuickItem* one = left.takeLast();
        field = one->inherits("QQuickTextInput") && one->isVisible() ? one : nullptr;
        left.append(one->childItems());
    }
    QVERIFY(field != nullptr);
    field->forceActiveFocus();
    key();
    QVERIFY(m_editor->hasLyricStyle());

    root()->forceActiveFocus();
    openSection(QStringLiteral("lyricStyle"));
    key();
    QVERIFY(!m_editor->hasLyricStyle());
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::resetsEverythingOnlyWhenAskedTwice() {
    const QString lyrics = QString::fromUtf8(lw::style::kLyricsLayerId);
    m_editor->setValue(lyrics, QStringLiteral("fontSizePx"), 71);
    m_editor->setValue(lyrics, QStringLiteral("lyricStyle"), QStringLiteral("rail"));
    QCOMPARE(m_editor->kept().size(), 1);

    show();
    openSection(QStringLiteral("general"));

    press("resetEverything");
    QVERIFY(!m_editor->isDefault());
    press("resetEverythingSure");
    QVERIFY(m_editor->isDefault());
    QVERIFY(m_editor->kept().isEmpty());
    QVERIFY(g_complaints.isEmpty());
}

void TestMainWindow::saysWhichSectionIsOpenInTheList() {
    show();
    openSection(QStringLiteral("alerts"));

    QStringList marked;
    for (QQuickItem* row : itemsNamed(root(), QStringLiteral("categoryRow"))) {
        if (row->property("current").toBool()) {
            marked.append(row->property("label").toString());
        }
    }

    // One row is marked, whichever kind of section it is.
    QCOMPARE(marked.size(), 1);
    QCOMPARE(marked.first(), QStringLiteral("Notifications"));
}

void TestMainWindow::takesWhatIsChosenAwayWithOneButton() {
    show();

    // The words first: some are chosen, and a press of it takes them away.
    openSection(QStringLiteral("lyricStyle"));
    QQuickItem* none = itemNamed(root(), QStringLiteral("chooseNone"));
    QVERIFY(none != nullptr);
    QVERIFY(none->isVisible());
    QVERIFY(none->isEnabled());
    QCOMPARE(none->property("label").toString(), QStringLiteral("No lyrics"));

    QMetaObject::invokeMethod(none, "clicked");
    QVERIFY(!m_editor->hasLyricStyle());
    QVERIFY(!none->isEnabled());

    // A card and the words in it are another thing, and stay as they are.
    m_editor->setValue(QStringLiteral("lyrics"), QStringLiteral("cardStyle"), QStringLiteral("glass"));
    QVERIFY(!none->isEnabled());
    m_editor->setValue(QStringLiteral("lyrics"), QStringLiteral("lyricStyle"), QStringLiteral("fade"));
    m_editor->setValue(QStringLiteral("lyrics"), QStringLiteral("cardStyle"), QStringLiteral("glass"));
    QVERIFY(none->isEnabled());
    QMetaObject::invokeMethod(none, "clicked");
    QVERIFY(!m_editor->hasLyricStyle());
    QVERIFY(m_editor->hasCard());

    // The card has its own, and leaves nothing behind.
    openSection(QStringLiteral("cards"));
    QMetaObject::invokeMethod(none, "clicked");
    QVERIFY(!m_editor->hasCard());
    QVERIFY(!none->isEnabled());

    // Then a theme.
    QSignalSpy spy(m_themes.get(), &ThemeModel::chosen);
    openSection(QStringLiteral("themes"));
    QCOMPARE(none->property("label").toString(), QStringLiteral("No theme"));
    m_themes->choose(0);
    QCOMPARE(spy.count(), 1);
    m_editor->setDocument(spy.takeFirst().at(0).value<lw::style::StyleDocument>());
    QVERIFY(m_editor->hasScene());
    QVERIFY(none->isEnabled());
    QMetaObject::invokeMethod(none, "clicked");
    QCOMPARE(spy.count(), 1);

    openSection(QStringLiteral("screens"));
    QVERIFY(!none->isVisible());
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::staysInItsSectionWhenTheThemeGoes() {
    show();
    openSection(QStringLiteral("themes"));

    int orb = 0;
    while (orb < m_themes->rowCount() &&
           m_themes->data(m_themes->index(orb, 0), ThemeModel::NameRole).toString() != QStringLiteral("Orb")) {
        ++orb;
    }
    QVERIFY(orb < m_themes->rowCount());
    QSignalSpy spy(m_themes.get(), &ThemeModel::chosen);
    m_themes->choose(orb);
    m_editor->setDocument(spy.takeFirst().at(0).value<lw::style::StyleDocument>());

    // A group only a theme has: with the theme gone there is no such group,
    // and a window still showing it would be showing nothing.
    openSection(QStringLiteral("shape"));
    QCOMPARE(root()->property("main").toString(), QStringLiteral("themes"));
    QVERIFY(root()->property("looking").toBool());

    m_themes->chooseNone();
    m_editor->setDocument(spy.takeFirst().at(0).value<lw::style::StyleDocument>());
    QVERIFY(!m_editor->hasScene());
    QTRY_COMPARE(root()->property("section").toString(), QStringLiteral("themes"));
    QVERIFY(root()->property("looking").toBool());
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::turnsAPlayerOffAndOn() {
    using lw::core::MediaPlayer;
    using lw::core::PlaybackState;

    // One turned off earlier and not open now, and two that are.
    m_settings->setPlayerIgnored(QStringLiteral("gone"), QStringLiteral("Gone"), true);
    const MediaPlayer music{QStringLiteral("Music.exe"), QStringLiteral("Music"), PlaybackState::Playing};
    const MediaPlayer browser{QStringLiteral("Browser"), QStringLiteral("A browser"), PlaybackState::Playing};
    m_page->setPlayers({music, browser}, browser.id);

    show();
    openSection(QStringLiteral("players"));

    const auto rows = [this] { return itemsNamed(root(), QStringLiteral("playerSwitch")); };
    const auto said = [&rows](const char* what) {
        QStringList all;
        for (QQuickItem* row : rows()) {
            all.append(row->property(what).toString());
        }
        return all;
    };
    QCOMPARE(said("label"), QStringList({QStringLiteral("A browser"), QStringLiteral("Gone"),
                                         QStringLiteral("Music")}));
    QCOMPARE(said("checked"), QStringList({QStringLiteral("true"), QStringLiteral("false"),
                                           QStringLiteral("true")}));
    QCOMPARE(said("note"), QStringList({QStringLiteral("The song is taken from here now"),
                                        QStringLiteral("Not open"), QStringLiteral("Playing")}));

    // Turned off, it says so and stays where it is.
    QMetaObject::invokeMethod(rows().at(0), "toggled", Q_ARG(bool, false));
    QVERIFY(m_settings->ignoredPlayers().contains(browser.id));
    m_page->setPlayers({music, browser}, music.id);
    QCOMPARE(said("checked").first(), QStringLiteral("false"));
    QCOMPARE(said("note").first(), QStringLiteral("Playing"));
    QCOMPARE(said("note").last(), QStringLiteral("The song is taken from here now"));

    // And one turned on again while it is closed does not go from under the
    // switch.
    QMetaObject::invokeMethod(rows().at(1), "toggled", Q_ARG(bool, true));
    QVERIFY(!m_settings->ignoredPlayers().contains(QStringLiteral("gone")));
    QCOMPARE(rows().size(), 3);
    QCOMPARE(said("checked").at(1), QStringLiteral("true"));

    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::putsThePreviewAwayForASettingsPage() {
    show();
    openSection(QStringLiteral("general"));

    QQuickItem* look = itemNamed(root(), QStringLiteral("lookArea"));
    QQuickItem* pane = itemNamed(root(), QStringLiteral("settingsPane"));

    QVERIFY(look != nullptr);
    QVERIFY(pane != nullptr);

    // There is nothing to preview about where the log folder is.
    QVERIFY(!look->isVisible());
    QVERIFY(pane->isVisible());

    openSection(QStringLiteral("text"));
    QVERIFY(look->isVisible());
    QVERIFY(!pane->isVisible());
}

void TestMainWindow::stopsThePlaceholderSongWhileASettingIsShowing() {
    show();
    openSection(QStringLiteral("themes"));
    QVERIFY(m_preview->isRunning());

    openSection(QStringLiteral("lyrics"));

    // The one timer in the application that is not driven by the music runs
    // only while somebody is watching what it does.
    QVERIFY(!m_preview->isRunning());
}

void TestMainWindow::offersTheScreensAndShowsTheOneChosen() {
    show();
    openSection(QStringLiteral("screens"));

    // Each with a picture of its own to be known by.
    const QList<QQuickItem*> offered = itemsNamed(root(), QStringLiteral("screenCard"));
    QCOMPARE(offered.size(), 32);
    for (QQuickItem* card : offered) {
        const QString look = card->property("look").toString();
        QVERIFY2(QFile::exists(QStringLiteral(":/lw/app/previews/screens/%1.jpg").arg(look)),
                 qPrintable(look));
    }

    const auto shown = [this]() -> QObject* {
        QQuickItem* loader = itemNamed(root(), QStringLiteral("screenPreview"));
        return loader == nullptr ? nullptr : loader->property("item").value<QObject*>();
    };
    QVERIFY(shown() != nullptr);
    QCOMPARE(shown()->property("look").toString(), m_settings->screenLook());

    QVERIFY(QMetaObject::invokeMethod(offered.last(), "clicked"));
    QCOMPARE(m_settings->screenLook(), offered.last()->property("look").toString());
    QCOMPARE(shown()->property("look").toString(), m_settings->screenLook());

    // And nothing of the wallpaper's look is offered beside them.
    QVERIFY(itemNamed(root(), QStringLiteral("screenMixer")) != nullptr);
    draw();
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));

    // The wallpaper's preview is not left drawing underneath, and comes back.
    openSection(QStringLiteral("themes"));
    QVERIFY(shown() == nullptr);
}

void TestMainWindow::offersColoursForTheScreensThatHaveThem() {
    show();
    m_settings->setScreenLook(QStringLiteral("shadow"));
    openSection(QStringLiteral("screens"));
    QVERIFY(itemNamed(root(), QStringLiteral("screenColours")) == nullptr);

    m_settings->setScreenLook(QStringLiteral("blocks"));
    QQuickItem* colours = itemNamed(root(), QStringLiteral("screenColours"));
    QVERIFY(colours != nullptr);
    QQuickItem* lyrics = itemNamed(root(), QStringLiteral("screenColour-lyrics"));
    QQuickItem* background = itemNamed(root(), QStringLiteral("screenColour-background"));
    QQuickItem* swap = itemNamed(root(), QStringLiteral("screenSwap"));
    QQuickItem* reset = itemNamed(root(), QStringLiteral("resetScreenColours"));
    QVERIFY(lyrics != nullptr && background != nullptr && swap != nullptr && reset != nullptr);
    QCOMPARE(lyrics->property("value").value<QColor>(), QColor(QStringLiteral("#ffffff")));
    QCOMPARE(background->property("value").value<QColor>(), QColor(QStringLiteral("#e2000f")));
    QVERIFY(swap->property("checked").toBool());
    QVERIFY(!reset->isEnabled());

    // What is chosen is shown at once, by the control and by the preview.
    const QColor blue(QStringLiteral("#1747e0"));
    QVERIFY(QMetaObject::invokeMethod(background, "picked", Q_ARG(QColor, blue)));
    QVERIFY(QMetaObject::invokeMethod(swap, "toggled", Q_ARG(bool, false)));
    QCOMPARE(background->property("value").value<QColor>(), blue);
    QVERIFY(!swap->property("checked").toBool());
    QVERIFY(reset->isEnabled());
    QQuickItem* loader = itemNamed(root(), QStringLiteral("screenPreview"));
    auto* song = loader->property("item").value<QObject*>()->property("song").value<QObject*>();
    QCOMPARE(song->property("options").toMap().value(QStringLiteral("background")).toString(),
             blue.name());
    // And by the same controls: one that was made anew under the mouse would shut
    // the colour picker that is open on it.
    QCOMPARE(itemNamed(root(), QStringLiteral("screenColours")), colours);

    // Chant has its own.
    m_settings->setScreenLook(QStringLiteral("chant"));
    QCOMPARE(itemNamed(root(), QStringLiteral("screenColour-background"))
                 ->property("value")
                 .value<QColor>(),
             QColor(QStringLiteral("#e2000f")));

    m_settings->setScreenLook(QStringLiteral("blocks"));
    reset = itemNamed(root(), QStringLiteral("resetScreenColours"));
    QVERIFY(QMetaObject::invokeMethod(reset, "clicked"));
    QVERIFY(m_settings->screenOptions().isEmpty());

    // The colour it comes with is no choice, and the album's is one.
    const auto kept = [&](const char* look) {
        return m_settings->screenOptions().value(QLatin1String(look)).toMap();
    };
    background = itemNamed(root(), QStringLiteral("screenColour-background"));
    QVERIFY(QMetaObject::invokeMethod(background, "picked", Q_ARG(QColor, blue)));
    QVERIFY(QMetaObject::invokeMethod(background, "albumPicked"));
    QCOMPARE(kept("blocks"), QVariantMap({{QStringLiteral("background"), QStringLiteral("album")}}));
    QVERIFY(background->property("fromAlbum").toBool());
    QCOMPARE(background->property("value"), background->property("albumColour"));
    QVERIFY(QMetaObject::invokeMethod(background, "picked", Q_ARG(QColor, QColor(QStringLiteral("#e2000f")))));
    QVERIFY(m_settings->screenOptions().isEmpty());

    // Belt has the album's to begin with, all but its band.
    m_settings->setScreenLook(QStringLiteral("belt"));
    background = itemNamed(root(), QStringLiteral("screenColour-background"));
    QQuickItem* band = itemNamed(root(), QStringLiteral("screenColour-band"));
    QVERIFY(background->property("fromAlbum").toBool());
    QVERIFY(!band->property("fromAlbum").toBool());
    QQuickItem* whole = itemNamed(root(), QStringLiteral("albumScreenColours"));
    QVERIFY(whole->isEnabled());
    QVERIFY(QMetaObject::invokeMethod(whole, "clicked"));
    QVERIFY(band->property("fromAlbum").toBool());
    QVERIFY(!whole->isEnabled());

    // The looks of it are shown as pictures. The one it comes with is no choice, and
    // the colours come and go with them.
    QQuickItem* looks = itemNamed(root(), QStringLiteral("screenLooks"));
    QVERIFY(looks != nullptr && looks->isVisible());
    for (const char* screen : {"belt", "gatefold", "kaleidoscope", "fish", "statue"}) {
        m_settings->setScreenLook(QLatin1String(screen));
        const QStringList names = looks->property("options").toStringList();
        QCOMPARE(names.size(), qstrcmp(screen, "fish") == 0 || qstrcmp(screen, "statue") == 0 ? 3 : 4);
        QCOMPARE(looks->property("value").toString(), names.first());
        for (const QString& name : names) {
            const QString picture =
                QStringLiteral(":/lw/app/previews/%1/%2.jpg").arg(looks->property("folder").toString(), name);
            QVERIFY2(QFile::exists(picture), qPrintable(picture));
        }
    }
    m_settings->setScreenLook(QStringLiteral("belt"));
    background = itemNamed(root(), QStringLiteral("screenColour-background"));
    QVERIFY(background->isVisible());
    QVERIFY(QMetaObject::invokeMethod(looks, "chosen", Q_ARG(QString, QStringLiteral("belt/colours"))));
    QCOMPARE(kept("belt").value(QStringLiteral("look")).toString(), QStringLiteral("colours"));
    QCOMPARE(looks->property("value").toString(), QStringLiteral("belt/colours"));
    QVERIFY(!background->isVisible());
    reset = itemNamed(root(), QStringLiteral("resetScreenColours"));
    QVERIFY(QMetaObject::invokeMethod(reset, "clicked"));
    QCOMPARE(kept("belt"), QVariantMap({{QStringLiteral("look"), QStringLiteral("colours")}}));
    QVERIFY(!reset->isEnabled());
    QVERIFY(QMetaObject::invokeMethod(looks, "chosen", Q_ARG(QString, QStringLiteral("belt/cover"))));
    QVERIFY(m_settings->screenOptions().value(QStringLiteral("belt")).toMap().isEmpty());

    // Eclipse is black or white, and has a light of its own in each.
    m_settings->setScreenLook(QStringLiteral("eclipse"));
    QQuickItem* theme = itemNamed(root(), QStringLiteral("screenTheme"));
    QQuickItem* light = itemNamed(root(), QStringLiteral("screenColour-light"));
    QQuickItem* whiteLight = itemNamed(root(), QStringLiteral("screenColour-whiteLight"));
    QVERIFY(theme != nullptr && theme->isVisible());
    QVERIFY(!looks->isVisible());
    QVERIFY(light->isVisible() && !whiteLight->isVisible());
    QVERIFY(QMetaObject::invokeMethod(theme, "chosen", Q_ARG(QString, QStringLiteral("White"))));
    QVERIFY(!light->isVisible() && whiteLight->isVisible());
    QCOMPARE(whiteLight->property("value").value<QColor>(), QColor(Qt::black));
    QCOMPARE(kept("eclipse"), QVariantMap({{QStringLiteral("white"), true}}));

    draw();
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

// Each is marked in the gallery for following the words, until it is told not to.
void TestMainWindow::letsEveryScreenGoByTheLine() {
    show();
    openSection(QStringLiteral("screens"));
    QQuickItem* words = itemNamed(root(), QStringLiteral("screenWords"));
    QVERIFY(words != nullptr);

    const QString kept = QStringLiteral("words");
    for (QQuickItem* card : itemsNamed(root(), QStringLiteral("screenCard"))) {
        const QString look = card->property("look").toString();
        QVERIFY(QMetaObject::invokeMethod(card, "clicked"));
        QQuickItem* mark = itemNamed(card, QStringLiteral("wordByWordMark"));
        QVERIFY2(mark != nullptr && mark->isVisible(), qPrintable(look));
        QVERIFY2(words->isEnabled() && words->property("checked").toBool(), qPrintable(look));

        QVERIFY(QMetaObject::invokeMethod(words, "toggled", Q_ARG(bool, false)));
        QCOMPARE(m_settings->screenOptions().value(look).toMap(), QVariantMap({{kept, false}}));
        QVERIFY2(!words->property("checked").toBool() && !mark->isVisible(), qPrintable(look));
        // The ones that need a graphics card give way to another without one.
        auto* shown = itemNamed(root(), QStringLiteral("screenPreview"))->property("item").value<QObject*>();
        if (shown->property("drawn").toMap().value(QStringLiteral("id")).toString() == look) {
            QVERIFY2(shown->property("song").value<QObject*>()->property("byLine").toBool(), qPrintable(look));
        }

        // The way it comes is no choice.
        QVERIFY(QMetaObject::invokeMethod(words, "toggled", Q_ARG(bool, true)));
        QVERIFY(m_settings->screenOptions().isEmpty());
        QVERIFY(words->property("checked").toBool() && mark->isVisible());
    }

    // It is not one of the colours.
    m_settings->setScreenLook(QStringLiteral("blocks"));
    QVERIFY(QMetaObject::invokeMethod(words, "toggled", Q_ARG(bool, false)));
    QVERIFY(!itemNamed(root(), QStringLiteral("resetScreenColours"))->isEnabled());

    // And there is nothing to choose while no song goes by the word.
    m_settings->setWordByWord(false);
    QVERIFY(!words->isEnabled() && !words->property("checked").toBool());
    draw();
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

// The same for the lyric styles that can, each of which keeps its own answer.
void TestMainWindow::letsALyricStyleGoByTheLine() {
    const QString lyrics = QString::fromUtf8(lw::style::kLyricsLayerId);
    const QString style = QStringLiteral("lyricStyle");
    m_lyricStyles->setChooser(
        [this](const QString& key, const QString& id) { return m_editor->documentWith(key, id); });
    connect(m_editor.get(), &StyleEditor::documentChanged, m_lyricStyles.get(),
            [this] { m_lyricStyles->setCurrentDocument(m_editor->document()); });
    show();
    openSection(style);

    const auto words = [this] { return itemNamed(root(), QStringLiteral("styleWords")); };
    const auto isMarked = [this](const QString& name) {
        for (QQuickItem* card : itemsNamed(root(), QStringLiteral("lyricStyleCard"))) {
            if (card->property("name").toString() == name) {
                return itemNamed(card, QStringLiteral("wordByWordMark"))->isVisible();
            }
        }
        return false;
    };

    // Nothing to choose about one that never does.
    m_editor->setValue(lyrics, style, QStringLiteral("slab"));
    draw();
    QVERIFY(words() == nullptr);

    m_editor->setValue(lyrics, style, QStringLiteral("swell"));
    QTRY_VERIFY(words() != nullptr);
    QVERIFY(words()->isEnabled() && words()->property("checked").toBool());
    QVERIFY(isMarked(QStringLiteral("Swell")) && isMarked(QStringLiteral("Hinge")));

    QVERIFY(QMetaObject::invokeMethod(words(), "toggled", Q_ARG(bool, false)));
    QTRY_VERIFY(!words()->property("checked").toBool());
    QVERIFY(!isMarked(QStringLiteral("Swell")) && isMarked(QStringLiteral("Hinge")));

    m_editor->setValue(lyrics, style, QStringLiteral("hinge"));
    QTRY_VERIFY(words() != nullptr && words()->property("checked").toBool());
    QVERIFY(!isMarked(QStringLiteral("Swell")));
    m_editor->setValue(lyrics, style, QStringLiteral("swell"));
    QTRY_VERIFY(words() != nullptr && !words()->property("checked").toBool());

    QVERIFY(QMetaObject::invokeMethod(words(), "toggled", Q_ARG(bool, true)));
    QTRY_VERIFY(words()->property("checked").toBool());
    m_settings->setWordByWord(false);
    QVERIFY(!words()->isEnabled() && !words()->property("checked").toBool());
    draw();
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

// Some come in sets of colours, and a set is chosen as one.
void TestMainWindow::offersSetsOfColoursForTheNewerScreens() {
    show();
    m_settings->setScreenLook(QStringLiteral("blocks"));
    openSection(QStringLiteral("screens"));
    QQuickItem* sets = itemNamed(root(), QStringLiteral("screenSets"));
    QVERIFY(sets != nullptr && !sets->isVisible());

    const auto kept = [&](const QString& screen) { return m_settings->screenOptions().value(screen).toMap(); };
    const auto choose = [&](const QString& name) {
        return QMetaObject::invokeMethod(sets, "chosen", Q_ARG(QString, name));
    };
    const QString id = QStringLiteral("id");
    const QString colours = QStringLiteral("colours");
    for (const QString& screen : {QStringLiteral("statue"), QStringLiteral("kaleidoscope"), QStringLiteral("fish"),
                                  QStringLiteral("smoke")}) {
        m_settings->setScreenLook(screen);
        QVERIFY(sets->isVisible());
        QVERIFY(itemNamed(root(), QStringLiteral("screenColours")) == nullptr);

        // The album's are the last, and each is told from the others by its colours.
        const QVariantList offered = sets->property("sets").toList();
        QCOMPARE(offered.size(), 6);
        QSet<QStringList> shown;
        for (const QVariant& set : offered) {
            const QStringList strips = set.toMap().value(colours).toStringList();
            QVERIFY(strips.size() >= 2);
            QVERIFY(!set.toMap().value(QStringLiteral("name")).toString().isEmpty());
            shown.insert(strips);
        }
        QCOMPARE(shown.size(), offered.size());
        const QString first = offered.first().toMap().value(id).toString();
        const QString second = offered.at(1).toMap().value(id).toString();
        QCOMPARE(offered.last().toMap().value(id).toString(), QStringLiteral("album"));
        QCOMPARE(sets->property("value").toString(), first);

        // The one it comes with is no choice, and a colour kept by itself goes.
        m_settings->setScreenOption(screen, QStringLiteral("lyrics"), QStringLiteral("#12dcc0"));
        for (const QString& name : {second, QStringLiteral("album")}) {
            QVERIFY(choose(name));
            QCOMPARE(kept(screen), QVariantMap({{colours, name}}));
            QCOMPARE(sets->property("value").toString(), name);
        }
        QVERIFY(choose(first));
        QVERIFY(m_settings->screenOptions().isEmpty());
    }

    // By its box, and the look stays as it was.
    const QString statue = QStringLiteral("statue");
    const QString look = QStringLiteral("look");
    m_settings->setScreenLook(statue);
    m_settings->setScreenOption(statue, look, QStringLiteral("turn"));
    draw();
    QQuickItem* vase = itemNamed(root(), QStringLiteral("colourSet-vase"));
    QVERIFY(vase != nullptr && vase->width() > 40);
    QTest::mouseClick(m_view.get(), Qt::LeftButton, Qt::NoModifier,
                      vase->mapToScene(QPointF(vase->width() / 2, vase->height() / 2)).toPoint());
    QCOMPARE(kept(statue), QVariantMap({{colours, QStringLiteral("vase")}, {look, QStringLiteral("turn")}}));

    // With the cover in it a kaleidoscope is drawn in the colours the cover has.
    const QString kaleidoscope = QStringLiteral("kaleidoscope");
    m_settings->setScreenLook(kaleidoscope);
    m_settings->setScreenOption(kaleidoscope, look, QStringLiteral("cover"));
    QVERIFY(!sets->isVisible());
    m_settings->setScreenOption(kaleidoscope, look, QStringLiteral("glass"));
    QVERIFY(sets->isVisible());

    draw();
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::makesAPictureOfWhatIsInFront() {
    show();

    // From the sections about the look it is the look, and from the one about
    // the screens the screen. There is none to be seen in the settings.
    openSection(QStringLiteral("cards"));
    QQuickItem* button = itemNamed(root(), QStringLiteral("shareButton"));
    QVERIFY(button != nullptr && button->isVisible());
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QVERIFY(m_share->isOpen());
    QVERIFY(m_share->picture()->subject() != QStringLiteral("screen"));

    openSection(QStringLiteral("screens"));
    QVERIFY(button->isVisible());
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QCOMPARE(m_share->picture()->subject(), QStringLiteral("screen"));
    m_share->close();

    openSection(QStringLiteral("general"));
    QVERIFY(!button->isVisible());

    // Where no key can be heard there is none to choose, and still a way in.
    QQuickItem* key = itemNamed(root(), QStringLiteral("shareKey"));
    QVERIFY(key != nullptr && !key->isVisible());
    QQuickItem* now = itemNamed(root(), QStringLiteral("makePicture"));
    QVERIFY(now != nullptr && now->isVisible());
    QVERIFY(QMetaObject::invokeMethod(now, "clicked"));
    QVERIFY(m_share->isOpen());
    m_share->close();

    draw();
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::takesOnlyAKeyThatCanBeSpared() {
    // One heard in every window is taken from every window, so a letter
    // alone would be a letter nobody could type any more.
    QCOMPARE(ScreenWindow::keyFor(Qt::Key_F9, Qt::NoModifier), QStringLiteral("F9"));
    QCOMPARE(ScreenWindow::keyFor(Qt::Key_L, Qt::ControlModifier | Qt::AltModifier),
             QStringLiteral("Ctrl+Alt+L"));
    QCOMPARE(ScreenWindow::keyFor(Qt::Key_L, Qt::NoModifier), QString{});
    QCOMPARE(ScreenWindow::keyFor(Qt::Key_L, Qt::ShiftModifier), QString{});
    QCOMPARE(ScreenWindow::keyFor(Qt::Key_Control, Qt::ControlModifier), QString{});
    QCOMPARE(ScreenWindow::keyFor(Qt::Key_Escape, Qt::ControlModifier), QString{});
}

void TestMainWindow::emptiesTheCacheOnlyWhenAskedTwice() {
    show();
    openSection(QStringLiteral("general"));
    const QSignalSpy asked(m_page.get(), &SettingsPage::clearCacheRequested);

    press("emptyCache");
    QCOMPARE(asked.count(), 0);
    press("emptyCacheSure");
    QCOMPARE(asked.count(), 1);

    // And says that it is done, there being nothing else to see it by.
    QQuickItem* button = itemNamed(root(), QStringLiteral("emptyCache"));
    QVERIFY(button->isVisible());
    QVERIFY(!button->isEnabled());
    QCOMPARE(button->property("label").toString(), QStringLiteral("The lyrics cache is empty"));
}

void TestMainWindow::offersANewerVersionWhereThereIsOne() {
    show();
    openSection(QStringLiteral("about"));
    const QSignalSpy asked(m_page.get(), &SettingsPage::newVersionRequested);
    QVERIFY(!itemNamed(root(), QStringLiteral("getNewVersion"))->isVisible());

    m_page->setNewVersion(QStringLiteral("9.8.7"));
    QQuickItem* button = itemNamed(root(), QStringLiteral("getNewVersion"));
    QVERIFY(button->isVisible());
    QCOMPARE(button->property("label").toString(), QStringLiteral("Get version 9.8.7"));
    press("getNewVersion");
    QCOMPARE(asked.count(), 1);

    openSection(QStringLiteral("general"));
    QQuickItem* wanted = itemNamed(root(), QStringLiteral("checkForUpdates"));
    QVERIFY(wanted != nullptr);
    QVERIFY(wanted->property("checked").toBool());
    m_settings->setCheckForUpdates(false);
    QVERIFY(!wanted->property("checked").toBool());
}

void TestMainWindow::pausesBehindWindowsOnlyWhenAsked() {
    show();
    openSection(QStringLiteral("general"));
    QQuickItem* wanted = itemNamed(root(), QStringLiteral("pauseBehindWindows"));
    QVERIFY(wanted != nullptr);
    QVERIFY(!wanted->property("checked").toBool());

    QVERIFY(QMetaObject::invokeMethod(wanted, "toggled", Q_ARG(bool, true)));
    QVERIFY(m_settings->pauseBehindWindows());
    QVERIFY(wanted->property("checked").toBool());
}

void TestMainWindow::isNeverLargerThanTheDisplay() {
    using lw::app::MainWindow;
    const QSize wanted(1340, 840);

    QCOMPARE(MainWindow::fitting(wanted, QSize(1904, 992)), wanted);
    // 1920 by 1080 at a hundred and fifty percent.
    QCOMPARE(MainWindow::fitting(wanted, QSize(1264, 632)), QSize(1264, 632));
    QCOMPARE(MainWindow::fitting(wanted, QSize(1904, 632)), QSize(1340, 632));
}

// The application runs all day and this window is open for a minute of it.
// Only hidden, it would hold on to every gallery it had shown until the end.
void TestMainWindow::keepsNothingInMemoryOnceItIsClosed() {
    using lw::app::MainWindow;
    MainWindow window(*m_editor, *m_preview, *m_themes, *m_lyricStyles, *m_cardStyles,
                      *m_settings, *m_page, *m_icons, *m_screens, *m_share);
    QSignalSpy opened(&window, &MainWindow::openChanged);

    const auto shown = [] {
        QPointer<QQuickView> found;
        for (QWindow* each : QGuiApplication::topLevelWindows()) {
            if (each->title() == QLatin1String("LyricsBackdrop")) {
                found = qobject_cast<QQuickView*>(each);
            }
        }
        return found;
    };

    window.show(QString::fromUtf8(MainWindow::kThemes));
    QPointer<QQuickView> view = shown();
    QVERIFY(view != nullptr);
    QVERIFY(window.isOpen());
    QTRY_VERIFY(m_preview->isRunning());

    // Moved to where somebody wants it.
    const QRect place = view->geometry().adjusted(6, 4, -8, -10);
    view->setGeometry(place);
    QCOMPARE(view->geometry(), place);

    view->close();
    QVERIFY(!window.isOpen());
    QVERIFY(!window.isVisible());
    QCOMPARE(opened.last().first().toBool(), false);
    QVERIFY(!m_preview->isRunning());
    QTRY_VERIFY(view.isNull());

    // The room it took is given back in a moment.
    const auto* closed = window.findChild<QTimer*>(QStringLiteral("closed"));
    QVERIFY(closed != nullptr);
    QVERIFY(closed->isActive());

    // And it comes back where it was, at the section asked for, with nothing
    // taken from under it.
    window.show(QString::fromUtf8(MainWindow::kSettings));
    QVERIFY(!closed->isActive());
    view = shown();
    QVERIFY(view != nullptr);
    QVERIFY(window.isOpen());
    QCOMPARE(view->geometry(), place);
    QCOMPARE(view->rootObject()->property("section").toString(), QString::fromUtf8(MainWindow::kSettings));

    // Filling the display, it comes back filling it.
    view->showMaximized();
    QTRY_COMPARE(view->visibility(), QWindow::Maximized);
    view->close();
    QTRY_VERIFY(view.isNull());
    window.show(QString::fromUtf8(MainWindow::kThemes));
    view = shown();
    QVERIFY(view != nullptr);
    QTRY_COMPARE(view->visibility(), QWindow::Maximized);

    // In the taskbar it is only out of the way.
    view->showMinimized();
    QVERIFY(!window.isOpen());
    QTest::qWait(50);
    QVERIFY(!view.isNull());
}

void TestMainWindow::showsABarWhereverThereIsMoreThanFits() {
    show();
    openSection(QStringLiteral("lyricStyle"));

    const auto bars = [this] {
        int count = 0;
        for (const QQuickItem* bar : itemsNamed(root(), QStringLiteral("scrollBar"))) {
            // Seen without the list having moved, and without the mouse.
            const auto* thumb = bar->property("contentItem").value<QQuickItem*>();
            qreal seen = thumb == nullptr ? 0.0 : thumb->opacity();
            if (thumb != nullptr && !thumb->childItems().isEmpty()) {
                seen *= thumb->childItems().first()->opacity();
            }
            count += bar->isVisible() && bar->height() > 0 && seen > 0.3 ? 1 : 0;
        }
        return count;
    };
    // The gallery's, the settings' and the one of the fonts among them.
    QVERIFY2(bars() >= 3, qPrintable(QString::number(bars())));

    // A page with room for everything has none.
    openSection(QStringLiteral("sync"));
    QCOMPARE(bars(), 0);
}

void TestMainWindow::leavesTheWheelToThePage() {
    show();
    openSection(QStringLiteral("lyricStyle"));

    QQuickItem* panel = itemNamed(root(), QStringLiteral("propertyPanel"));
    QVERIFY(panel != nullptr);
    const StyleDocument before = m_editor->document();

    // Over the whole height of the settings, so over every slider in sight.
    for (qreal y = 10; y < panel->height(); y += 12) {
        const QPointF at = panel->mapToScene(QPointF(panel->width() / 2, y));
        QWheelEvent wheel(at, m_view->mapToGlobal(at), QPoint(), QPoint(0, -120), Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(m_view.get(), &wheel);
        QTest::qWait(5);
    }
    draw();
    QVERIFY(m_editor->document() == before);
}

void TestMainWindow::answersTheKeyboard() {
    show();
    openSection(QStringLiteral("general"));

    // Tab gets to everything, and each thing once on the way round.
    QStringList reached;
    QQuickItem* resetButton = itemNamed(root(), QStringLiteral("resetEverything"));
    m_editor->setValue(QString::fromUtf8(lw::style::kLyricsLayerId), QStringLiteral("fontSizePx"), 71);
    draw();
    bool found = false;
    for (int step = 0; step < 60 && !found; ++step) {
        QTest::keyClick(m_view.get(), Qt::Key_Tab);
        const QQuickItem* focused = m_view->activeFocusItem();
        QVERIFY(focused != nullptr);
        reached.append(focused->property("says").toString());
        found = focused->parentItem() == resetButton;
    }
    QVERIFY2(found, qPrintable(reached.join(QLatin1Char('|'))));

    // The space bar presses it.
    QTest::keyClick(m_view.get(), Qt::Key_Space);
    draw();
    QVERIFY(itemNamed(root(), QStringLiteral("resetEverythingSure"))->isVisible());

    // The arrows move a slider, a step at a time and back.
    openSection(QStringLiteral("sync"));
    for (int step = 0; step < 60; ++step) {
        QTest::keyClick(m_view.get(), Qt::Key_Tab);
        if (m_view->activeFocusItem()->property("stepSize").toInt() == 50) {
            break;
        }
    }
    QTest::keyClick(m_view.get(), Qt::Key_Right);
    QCOMPARE(m_settings->manualOffsetMs(), 50);
    QTest::keyClick(m_view.get(), Qt::Key_Left);
    QTest::keyClick(m_view.get(), Qt::Key_Left);
    QCOMPARE(m_settings->manualOffsetMs(), -50);
}

void TestMainWindow::namesEverythingThatCanBePressed() {
    show();
    for (const QString& section : everySection()) {
        openSection(section);
        int count = 0;
        QList<QQuickItem*> rest{root()};
        while (!rest.isEmpty()) {
            QQuickItem* item = rest.takeLast();
            if (!item->isVisible()) {
                continue;
            }
            rest.append(item->childItems());
            if (item->activeFocusOnTab() && item->property("says").isValid()) {
                ++count;
                QVERIFY2(!item->property("says").toString().trimmed().isEmpty(),
                         qPrintable(section + QLatin1String(": ") + item->parentItem()->metaObject()->className()));
            }
        }
        QVERIFY2(count > 8, qPrintable(section));
    }
}

void TestMainWindow::undoesOnlyWhatIsInSight() {
    const QString lyrics = QString::fromUtf8(lw::style::kLyricsLayerId);
    show();
    m_view->requestActivate();
    openSection(QStringLiteral("lyricStyle"));
    m_editor->setValue(lyrics, QStringLiteral("fontSizePx"), 71);
    QVERIFY(m_editor->canUndo());

    openSection(QStringLiteral("general"));
    QTest::keySequence(m_view.get(), QKeySequence(QKeySequence::Undo));
    QVERIFY(m_editor->canUndo());

    openSection(QStringLiteral("lyricStyle"));
    QTest::keySequence(m_view.get(), QKeySequence(QKeySequence::Undo));
    QVERIFY(!m_editor->canUndo());
}

void TestMainWindow::callsADisplayByWhatTellsItApart() {
    QCOMPARE(SettingsPage::labelFor(1, QStringLiteral("DELL U2720Q "), QSize(3840, 2160)),
             QStringLiteral("Display 1, DELL U2720Q (3840 \u00d7 2160)"));
    QCOMPARE(SettingsPage::labelFor(2, QString{}, QSize(1920, 1080)),
             QStringLiteral("Display 2 (1920 \u00d7 1080)"));

    // One for each there is, and one for whichever is the primary.
    QCOMPARE(m_page->screenLabels().size(), m_page->availableScreens().size());
    QCOMPARE(m_page->screenLabels().first(), QStringLiteral("Primary display"));
}

void TestMainWindow::showsWhoseWorkIsInHere() {
    show();
    openSection(QStringLiteral("about"));
    QVERIFY(itemNamed(root(), QStringLiteral("notices")) == nullptr);

    // The author and the licence, without anything to press.
    const QQuickItem* copyright = itemNamed(root(), QStringLiteral("copyright"));
    QVERIFY(copyright != nullptr);
    QVERIFY(copyright->property("text").toString().contains(QStringLiteral("LyricsBackdrop by Mutaf")));
    QVERIFY(copyright->property("text").toString().contains(
        QStringLiteral("GNU General Public License 3")));
    QCOMPARE(itemNamed(root(), QStringLiteral("madeBy"))->property("text").toString(),
             QStringLiteral("Made by Mutaf"));

    press("readNotices");
    const QQuickItem* notices = itemNamed(root(), QStringLiteral("notices"));
    QVERIFY(notices != nullptr);
    QVERIFY(notices->property("text").toString().contains(QStringLiteral("Real-ESRGAN")));
    QVERIFY2(g_complaints.isEmpty(), qPrintable(g_complaints.join(QLatin1Char('\n'))));
}

void TestMainWindow::drawsAThemeInTheGalleryWithoutTheSong() {
    show();
    openSection(QStringLiteral("themes"));

    // Pointed at, a card draws its theme live.
    QQuickItem* card = cards().first();
    QTest::mouseMove(m_view.get(),
                     card->mapToScene(QPointF(card->width() / 2, card->height() / 2)).toPoint());
    draw();
    const QList<QQuickItem*> songs = itemsNamed(card, QStringLiteral("trackLine"));
    QVERIFY(!songs.isEmpty());
    for (const QQuickItem* song : songs) {
        QVERIFY(!song->isVisible());
    }
}

// The wallpaper is left out of a card, so nothing in the scene is to bend or
// mirror it either: the Orb did, and showed specks of it round the ball.
void TestMainWindow::drawsAThemeInTheGalleryWithoutTheWallpaper() {
    show();
    openSection(QStringLiteral("themes"));
    const QUrl wallpaper = QUrl::fromLocalFile(QStringLiteral("C:/no/such/wallpaper.jpg"));
    m_preview->setWallpaper(wallpaper, Qt::black);
    m_preview->setShowWallpaper(true);
    g_complaints.clear();

    bool seen = false;
    for (QQuickItem* card : cards()) {
        if (card->property("name").toString() != QStringLiteral("Orb")) {
            continue;
        }
        QQuickItem* loader = itemNamed(card, QStringLiteral("cardView"));
        QVERIFY(loader != nullptr);
        card->setProperty("capturing", true);
        QTRY_VERIFY_WITH_TIMEOUT(loader->property("item").value<QQuickItem*>() != nullptr, 10000);

        QList<QQuickItem*> left{loader->property("item").value<QQuickItem*>()};
        int scenes = 0;
        while (!left.isEmpty()) {
            QQuickItem* item = left.takeFirst();
            left.append(item->childItems());
            if (item->property("behindTheWords").isValid()) {
                ++scenes;
                QVERIFY(item->property("wallpaperUrl").toUrl() != wallpaper);
            }
        }
        QCOMPARE(scenes, 2);
        seen = true;
    }
    QVERIFY2(seen, "no card for the Orb");
}

void TestMainWindow::putsThePictureAwayWhileTheCardMoves() {
    show();
    openSection(QStringLiteral("themes"));

    // What a card draws live lets through what is under it, so the picture
    // there would be seen with it, the words written over themselves.
    QQuickItem* card = cards().first();
    const QQuickItem* picture = itemNamed(card, QStringLiteral("cardPicture"));
    QVERIFY(picture != nullptr);
    QCOMPARE(picture->opacity(), 1.0);

    // From somewhere else: the mouse may have been left here before, and is
    // only noticed when it moves.
    QTest::mouseMove(m_view.get(), QPoint(2, 2));
    draw();
    QTest::mouseMove(m_view.get(),
                     card->mapToScene(QPointF(card->width() / 2, card->height() / 2)).toPoint());
    draw();
    QVERIFY(card->property("hovered").toBool());
    draw();
    QTRY_COMPARE_WITH_TIMEOUT(picture->opacity(), 0.0, 5000);

    // And it is there again once the mouse has gone.
    QTest::mouseMove(m_view.get(), QPoint(2, 2));
    draw();
    draw();
    QTRY_COMPARE_WITH_TIMEOUT(picture->opacity(), 1.0, 5000);
}

void TestMainWindow::showsTheWelcomeOnAFirstRun() {
    m_settings->setFirstRunComplete(false);
    show();

    QQuickItem* welcome = itemNamed(root(), QStringLiteral("welcome"));
    QVERIFY(welcome != nullptr);
    QVERIFY(welcome->isVisible());

    // Answering it puts it away for good, without a second window to close.
    m_page->finishFirstRun();
    draw();

    QVERIFY(itemNamed(root(), QStringLiteral("welcome")) == nullptr);
}

void TestMainWindow::showsNoWelcomeOnceItIsAnswered() {
    show();

    QVERIFY(itemNamed(root(), QStringLiteral("welcome")) == nullptr);
}

// Not QTEST_MAIN: the renderer has to be chosen before any window exists, and
// the software one draws without a graphics device.
int main(int argc, char* argv[]) {
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);

    QGuiApplication app(argc, argv);
    QGuiApplication::setAttribute(Qt::AA_Use96Dpi, true);

    TestMainWindow test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_main_window.moc"
