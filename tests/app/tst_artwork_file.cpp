#include "app/artwork_file.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QString>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using lw::app::ArtworkFile;

namespace {

// Invented pictures: a few bytes with the header a reader goes by. Nothing
// here decodes them, so there is nothing to be gained by shipping a real one.
[[nodiscard]] QByteArray somePng(char fill) {
    return QByteArrayLiteral("\x89PNG\r\n\x1a\n") + QByteArray(64, fill);
}

[[nodiscard]] QByteArray someJpeg(char fill) {
    return QByteArrayLiteral("\xff\xd8\xff\xe0") + QByteArray(64, fill);
}

}  // namespace

// The album art, written where a view can open it.
class TestArtworkFile : public QObject {
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void writesThePictureAndSaysWhereItIs();
    void writesTheSamePictureOnlyOnce();
    void givesANewPictureANewName();
    void goesBackAndForthBetweenTwoNames();
    void saysThereIsNoneWhenThereIsNone();
    void namesTheFileAfterWhatIsInIt();
    void saysNothingWhenItCannotWrite();

private:
    std::unique_ptr<QTemporaryDir> m_directory;
    std::unique_ptr<ArtworkFile> m_artwork;
};

void TestArtworkFile::init() {
    m_directory = std::make_unique<QTemporaryDir>();
    QVERIFY(m_directory->isValid());

    m_artwork =
        std::make_unique<ArtworkFile>(QDir(m_directory->path()).filePath(QStringLiteral("art")));
}

void TestArtworkFile::cleanup() {
    m_artwork.reset();
    m_directory.reset();
}

void TestArtworkFile::writesThePictureAndSaysWhereItIs() {
    const QByteArray picture = somePng('a');
    const QString where = m_artwork->put(picture);

    QVERIFY(!where.isEmpty());
    QCOMPARE(m_artwork->path(), where);

    QFile written(where);
    QVERIFY(written.open(QIODevice::ReadOnly));
    QCOMPARE(written.readAll(), picture);
}

void TestArtworkFile::writesTheSamePictureOnlyOnce() {
    const QByteArray picture = somePng('a');
    const QString first = m_artwork->put(picture);

    const QFileInfo written(first);
    const QDateTime when = written.lastModified();

    // A media session hands over the same art every time its metadata is
    // read, which is often.
    QCOMPARE(m_artwork->put(picture), first);
    QCOMPARE(QFileInfo(first).lastModified(), when);
}

void TestArtworkFile::givesANewPictureANewName() {
    const QString first = m_artwork->put(somePng('a'));
    const QString second = m_artwork->put(somePng('b'));

    // A view that loads pictures by name keeps the one it has when the name
    // is the same, so a new picture has to arrive under a new name.
    QVERIFY(!second.isEmpty());
    QVERIFY2(second != first, qPrintable(second));
}

void TestArtworkFile::goesBackAndForthBetweenTwoNames() {
    const QString first = m_artwork->put(somePng('a'));
    const QString second = m_artwork->put(somePng('b'));
    const QString third = m_artwork->put(somePng('c'));

    // Two names, used in turn: a song every three minutes for a day is not
    // a directory with five hundred pictures in it.
    QCOMPARE(third, first);
    QVERIFY(second != third);

    const QDir directory(QFileInfo(first).absolutePath());
    QCOMPARE(directory.entryList(QDir::Files).size(), 2);
}

void TestArtworkFile::saysThereIsNoneWhenThereIsNone() {
    QVERIFY(!m_artwork->put(somePng('a')).isEmpty());

    // A track with no art at all, which is how a view is told to draw none.
    QVERIFY(m_artwork->put(QByteArray{}).isEmpty());
    QVERIFY(m_artwork->path().isEmpty());
}

void TestArtworkFile::namesTheFileAfterWhatIsInIt() {
    // A view decides how to read a file by its name, so the name has to say
    // what the bytes are.
    QVERIFY(m_artwork->put(somePng('a')).endsWith(QStringLiteral(".png")));
    QVERIFY(m_artwork->put(someJpeg('b')).endsWith(QStringLiteral(".jpg")));
}

void TestArtworkFile::saysNothingWhenItCannotWrite() {
    ArtworkFile nowhere{QString{}};

    // No directory to write to is not a reason to crash, and an empty path
    // is a view drawing no art.
    QVERIFY(nowhere.put(somePng('a')).isEmpty());
    QVERIFY(nowhere.path().isEmpty());
}

QTEST_MAIN(TestArtworkFile)
#include "tst_artwork_file.moc"
