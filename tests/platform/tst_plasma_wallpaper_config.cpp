#include "platform/plasma_wallpaper_config.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QObject>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using lw::platform::PlasmaWallpaper;
using lw::platform::readPlasmaWallpaper;

namespace {

// Written as Plasma writes it, which is why the parsing is worth testing at
// all: the shape of this file is the whole problem.
const QByteArray kImageWallpaper = R"([Containments][1]
activityId=placeholder
plugin=org.kde.plasma.folder

[Containments][1][Wallpaper][org.kde.image][General]
Image=file:///home/placeholder/Pictures/first.png
SlidePaths=/home/placeholder/Pictures
)";

const QByteArray kPlainPathWallpaper = R"([Containments][1][Wallpaper][org.kde.image][General]
Image=/home/placeholder/Pictures/first.png
)";

const QByteArray kColourOnly = R"([Containments][1][Wallpaper][org.kde.color][General]
Color=34,37,42
)";

const QByteArray kOurPlugin =
    R"([Containments][1][Wallpaper][com.github.smutaf.lyricswallpaper][General]
PreservedWallpaper=/home/placeholder/Pictures/first.png
Color=#101014
SocketName=lyrics-wallpaper-state
)";

// Two screens. The first desktop is the one that matters; a second screen's
// wallpaper says nothing about the first.
const QByteArray kTwoScreens =
    R"([Containments][1][Wallpaper][org.kde.image][General]
Image=/home/placeholder/Pictures/first.png

[Containments][7][Wallpaper][org.kde.image][General]
Image=/home/placeholder/Pictures/second.png
)";

QString writeConfig(const QTemporaryDir& directory, const QByteArray& contents) {
    const QString path = QDir(directory.path()).filePath(QStringLiteral("appletsrc"));

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return {};
    }
    file.write(contents);
    file.close();
    return path;
}

QString writePicture(const QTemporaryDir& directory, const QString& name) {
    const QString path = QDir(directory.path()).filePath(name);

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return {};
    }
    file.write(QByteArrayLiteral("not really a picture, but a file"));
    file.close();
    return path;
}

}  // namespace

class TestPlasmaWallpaperConfig : public QObject {
    Q_OBJECT

private slots:
    void init();

    void readsAnImageWrittenAsAUrl();
    void readsAnImageWrittenAsAPath();
    void readsAColourOnlyDesktop();
    void recognisesOurOwnPlugin();
    void readsThePreservedWallpaper();
    void readsTheFirstDesktopOnly();
    void resolvesAPackagedWallpaper();
    void ignoresAPictureThatIsNotThere();

    void survivesAMissingFile();
    void survivesAnEmptyFile();
    void survivesAFileOfSomethingElse();

    void findsPlasmasConfigurationPath();

private:
    QTemporaryDir m_directory;
};

void TestPlasmaWallpaperConfig::init() {
    QVERIFY(m_directory.isValid());
}

void TestPlasmaWallpaperConfig::readsAnImageWrittenAsAUrl() {
    QTemporaryDir pictures;
    QVERIFY(pictures.isValid());
    const QString picture = writePicture(pictures, QStringLiteral("first.png"));

    // Built rather than pasted in: the fixture is written the way Plasma
    // writes it on Linux, and a path from this machine has to become a URL
    // the same way Plasma would have made one.
    QByteArray contents = kImageWallpaper;
    contents.replace("file:///home/placeholder/Pictures/first.png",
                     QUrl::fromLocalFile(picture).toString().toUtf8());

    const PlasmaWallpaper wallpaper = readPlasmaWallpaper(writeConfig(m_directory, contents));

    QCOMPARE(wallpaper.imagePath, picture);
    QCOMPARE(wallpaper.pluginId, QStringLiteral("org.kde.image"));
    QVERIFY(!wallpaper.isOurs());
}

void TestPlasmaWallpaperConfig::readsAnImageWrittenAsAPath() {
    QTemporaryDir pictures;
    QVERIFY(pictures.isValid());
    const QString picture = writePicture(pictures, QStringLiteral("first.png"));

    QByteArray contents = kPlainPathWallpaper;
    contents.replace("/home/placeholder/Pictures/first.png", picture.toUtf8());

    // Plasma writes it both ways depending on how it was set.
    QCOMPARE(readPlasmaWallpaper(writeConfig(m_directory, contents)).imagePath, picture);
}

void TestPlasmaWallpaperConfig::readsAColourOnlyDesktop() {
    const PlasmaWallpaper wallpaper = readPlasmaWallpaper(writeConfig(m_directory, kColourOnly));

    // A desktop with no picture is not a failure to read one.
    QVERIFY(wallpaper.imagePath.isEmpty());
    QCOMPARE(wallpaper.color, QColor(34, 37, 42));
    QCOMPARE(wallpaper.pluginId, QStringLiteral("org.kde.color"));
}

void TestPlasmaWallpaperConfig::recognisesOurOwnPlugin() {
    const PlasmaWallpaper wallpaper = readPlasmaWallpaper(writeConfig(m_directory, kOurPlugin));

    // The first run flow asks this to know whether to explain how to switch.
    QVERIFY(wallpaper.isOurs());
    QCOMPARE(wallpaper.color, QColor(0x10, 0x10, 0x14));
}

void TestPlasmaWallpaperConfig::readsThePreservedWallpaper() {
    QTemporaryDir pictures;
    QVERIFY(pictures.isValid());
    const QString picture = writePicture(pictures, QStringLiteral("first.png"));

    QByteArray contents = kOurPlugin;
    contents.replace("/home/placeholder/Pictures/first.png", picture.toUtf8());

    // Once the plugin is the wallpaper, the user's own picture only exists
    // here, which is what keeps their desktop looking like their desktop.
    QCOMPARE(readPlasmaWallpaper(writeConfig(m_directory, contents)).imagePath, picture);
}

void TestPlasmaWallpaperConfig::readsTheFirstDesktopOnly() {
    QTemporaryDir pictures;
    QVERIFY(pictures.isValid());
    const QString first = writePicture(pictures, QStringLiteral("first.png"));
    const QString second = writePicture(pictures, QStringLiteral("second.png"));

    QByteArray contents = kTwoScreens;
    contents.replace("/home/placeholder/Pictures/first.png", first.toUtf8());
    contents.replace("/home/placeholder/Pictures/second.png", second.toUtf8());

    QCOMPARE(readPlasmaWallpaper(writeConfig(m_directory, contents)).imagePath, first);
}

void TestPlasmaWallpaperConfig::resolvesAPackagedWallpaper() {
    QTemporaryDir packaged;
    QVERIFY(packaged.isValid());

    const QString imagesDirectory =
        QDir(packaged.path()).filePath(QStringLiteral("contents/images"));
    QVERIFY(QDir().mkpath(imagesDirectory));

    QFile picture(QDir(imagesDirectory).filePath(QStringLiteral("1920x1080.png")));
    QVERIFY(picture.open(QIODevice::WriteOnly));
    picture.write(QByteArrayLiteral("a file standing in for a picture"));
    picture.close();

    QByteArray contents = kPlainPathWallpaper;
    contents.replace("/home/placeholder/Pictures/first.png", packaged.path().toUtf8());

    // Many of the wallpapers that ship with KDE are directories, not files.
    const PlasmaWallpaper wallpaper = readPlasmaWallpaper(writeConfig(m_directory, contents));
    QVERIFY(wallpaper.imagePath.endsWith(QStringLiteral("1920x1080.png")));
}

void TestPlasmaWallpaperConfig::ignoresAPictureThatIsNotThere() {
    const PlasmaWallpaper wallpaper =
        readPlasmaWallpaper(writeConfig(m_directory, kPlainPathWallpaper));

    // The file named does not exist, and reporting it would leave the view
    // waiting on an image that never loads.
    QVERIFY(wallpaper.imagePath.isEmpty());
}

void TestPlasmaWallpaperConfig::survivesAMissingFile() {
    const PlasmaWallpaper wallpaper =
        readPlasmaWallpaper(QDir(m_directory.path()).filePath(QStringLiteral("no-such-file")));

    QVERIFY(wallpaper.imagePath.isEmpty());
    QVERIFY(wallpaper.pluginId.isEmpty());
    QVERIFY(!wallpaper.isOurs());

    QVERIFY(readPlasmaWallpaper(QString{}).imagePath.isEmpty());
}

void TestPlasmaWallpaperConfig::survivesAnEmptyFile() {
    QVERIFY(readPlasmaWallpaper(writeConfig(m_directory, QByteArray{})).imagePath.isEmpty());
}

void TestPlasmaWallpaperConfig::survivesAFileOfSomethingElse() {
    const QByteArray nonsense = QByteArrayLiteral("<html><body>not an ini file</body></html>");
    const PlasmaWallpaper wallpaper = readPlasmaWallpaper(writeConfig(m_directory, nonsense));

    QVERIFY(wallpaper.imagePath.isEmpty());
    QVERIFY(!wallpaper.isOurs());
}

void TestPlasmaWallpaperConfig::findsPlasmasConfigurationPath() {
    const QString path = lw::platform::plasmaConfigPath();

    // The file itself only exists on a KDE machine; the path is worked out
    // the same way everywhere.
    QVERIFY(!path.isEmpty());
    QVERIFY(path.endsWith(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc")));
}

QTEST_GUILESS_MAIN(TestPlasmaWallpaperConfig)

#include "tst_plasma_wallpaper_config.moc"
