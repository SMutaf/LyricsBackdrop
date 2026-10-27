#include "style/style_document.h"
#include "style/style_migration.h"
#include "view/theme_loader.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>

using lw::style::readStyleOrLegacy;
using lw::style::StyleDocument;
using lw::view::ThemeLoader;

namespace {

bool writeFile(const QString& path, const QByteArray& contents) {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    return file.write(contents) == contents.size();
}

}  // namespace

class TestThemeLoader : public QObject {
    Q_OBJECT

private slots:
    void findsTheCompiledInTheme();
    void theCompiledInThemeIsAReadableDocument();
    void prefersAThemeEarlierInTheSearchPath();
    void listsEachNameOnce();
    void readsAThemeFromAPath();
    void returnsNothingForAMissingTheme();
    void returnsNothingForABrokenFile();
};

void TestThemeLoader::findsTheCompiledInTheme() {
    ThemeLoader loader;
    loader.setSearchPaths({});

    // The compiled-in theme is why a build straight out of the build
    // directory, with nothing installed, still draws something.
    QVERIFY(loader.availableThemes().contains(QString::fromUtf8(ThemeLoader::kDefaultThemeName)));

    const QJsonObject theme = loader.loadByName(QString::fromUtf8(ThemeLoader::kDefaultThemeName));
    QVERIFY(!theme.isEmpty());
    QCOMPARE(theme.value(QStringLiteral("name")).toString(), QStringLiteral("Default"));
}

void TestThemeLoader::theCompiledInThemeIsAReadableDocument() {
    ThemeLoader loader;
    loader.setSearchPaths({});

    QStringList problems;
    const StyleDocument document = readStyleOrLegacy(
        loader.loadByName(QString::fromUtf8(ThemeLoader::kDefaultThemeName)), &problems);

    // Nothing to complain about, and the same thing the schema's defaults
    // say: the theme that ships overrides nothing, because the defaults are
    // in the schema and not copied into a file beside it.
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join(QStringLiteral("; "))));
    QCOMPARE(document, StyleDocument::defaults());
}

void TestThemeLoader::prefersAThemeEarlierInTheSearchPath() {
    const QByteArray overridden = R"({"schemaVersion": 1, "name": "Overridden", "layers": []})";

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(writeFile(QDir(directory.path()).filePath(QStringLiteral("default.json")), overridden));

    ThemeLoader loader;
    loader.setSearchPaths({directory.path()});

    // A theme the user wrote wins over the one that shipped with the same
    // name.
    const QJsonObject theme = loader.loadByName(QString::fromUtf8(ThemeLoader::kDefaultThemeName));
    QCOMPARE(theme.value(QStringLiteral("name")).toString(), QStringLiteral("Overridden"));
}

void TestThemeLoader::listsEachNameOnce() {
    const QByteArray overridden = R"({"name": "Overridden", "layers": []})";
    const QByteArray placeholder = R"({"name": "Placeholder", "layers": []})";

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(writeFile(QDir(directory.path()).filePath(QStringLiteral("default.json")), overridden));
    QVERIFY(writeFile(QDir(directory.path()).filePath(QStringLiteral("placeholder.json")),
                      placeholder));

    ThemeLoader loader;
    loader.setSearchPaths({directory.path()});

    const QStringList names = loader.availableThemes();
    QCOMPARE(names.count(QStringLiteral("default")), 1);
    QVERIFY(names.contains(QStringLiteral("placeholder")));
}

void TestThemeLoader::readsAThemeFromAPath() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QByteArray sidebar = R"({"name": "Sidebar", "layers": []})";

    const QString path = QDir(directory.path()).filePath(QStringLiteral("sidebar.json"));
    QVERIFY(writeFile(path, sidebar));

    QCOMPARE(ThemeLoader::loadFromFile(path).value(QStringLiteral("name")).toString(),
             QStringLiteral("Sidebar"));
}

void TestThemeLoader::returnsNothingForAMissingTheme() {
    ThemeLoader loader;
    loader.setSearchPaths({});

    QVERIFY(loader.loadByName(QStringLiteral("no-such-theme")).isEmpty());
    QVERIFY(loader.loadByName(QString{}).isEmpty());
}

void TestThemeLoader::returnsNothingForABrokenFile() {
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QByteArray truncated = R"({"name": "Broken)";

    const QString path = QDir(directory.path()).filePath(QStringLiteral("broken.json"));
    QVERIFY(writeFile(path, truncated));

    // A broken theme leaves the view on its defaults rather than blank.
    QVERIFY(ThemeLoader::loadFromFile(path).isEmpty());
    QCOMPARE(readStyleOrLegacy(ThemeLoader::loadFromFile(path)), StyleDocument::defaults());
}

QTEST_GUILESS_MAIN(TestThemeLoader)

#include "tst_theme_loader.moc"
