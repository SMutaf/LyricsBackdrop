#include "app/style_preview.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"

#include <QColor>
#include <QObject>
#include <QSignalSpy>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QUrl>

using lw::app::StylePreview;
using lw::style::StyleDocument;

class TestStylePreview : public QObject {
    Q_OBJECT

private slots:
    void showsSomethingBeforeAnythingHasHappened();
    void showsInventedWordsAndNobodysSong();
    void singsWordByWordUntilToldNotTo();
    void goesRoundTheLoop();
    void standsStillWhileTheEditorIsClosed();
    void drawsTheStyleItIsGiven();
    void drawsTheWallpaperUnderneath();
    void knowsHowBigTheRealScreenIs();
};

void TestStylePreview::showsSomethingBeforeAnythingHasHappened() {
    const StylePreview preview;

    // An editor that opened onto an empty rectangle would say nothing about
    // the style until the first line arrived.
    QVERIFY(preview.activeLine() >= 0);
}

void TestStylePreview::showsInventedWordsAndNobodysSong() {
    StylePreview preview;
    const QStringList lines = preview.lyrics()->lines();

    QVERIFY(lines.size() >= 5);

    // The editor must never put somebody's lyrics on screen as decoration,
    // and a fixed set of lines means it looks the same every time it opens.
    for (const QString& line : lines) {
        QVERIFY2(line.contains(QStringLiteral("line"), Qt::CaseInsensitive), qPrintable(line));
    }

    QVERIFY(preview.lyrics()->hasSyncedLyrics());
}

void TestStylePreview::singsWordByWordUntilToldNotTo() {
    StylePreview preview;
    const QStringList lines = preview.lyrics()->lines();

    // Every word of every line, and each line's done before the next one: a
    // card's picture is taken towards the end of a line.
    const auto timedLines = [&preview] {
        int timed = 0;
        for (const QVariant& words : preview.lyrics()->lineWords()) {
            timed += words.toList().isEmpty() ? 0 : 1;
        }
        return timed;
    };
    QCOMPARE(timedLines(), lines.size());
    const QVariantList first = preview.lyrics()->lineWords().first().toList();
    QCOMPARE(first.size(), lines.first().split(QLatin1Char(' ')).size());
    QVERIFY(first.last().toMap().value(QStringLiteral("endMs")).toInt() < StylePreview::kLineIntervalMs);

    preview.setWordByWord(false);
    QCOMPARE(timedLines(), 0);
    QCOMPARE(preview.lyrics()->lines(), lines);

    preview.setWordByWord(true);
    QCOMPARE(timedLines(), lines.size());
}

void TestStylePreview::goesRoundTheLoop() {
    StylePreview preview;
    preview.setLineIntervalMs(5);

    const int first = preview.activeLine();
    preview.setRunning(true);

    QTRY_VERIFY(preview.activeLine() != first);

    // Round and round rather than off the end: the editor is open for as
    // long as somebody is choosing a colour.
    QTRY_COMPARE(preview.activeLine(), first);

    preview.setRunning(false);
}

void TestStylePreview::standsStillWhileTheEditorIsClosed() {
    StylePreview preview;
    preview.setLineIntervalMs(5);

    const int where = preview.activeLine();

    QVERIFY(!preview.isRunning());
    QTest::qWait(60);

    // A loop running behind a window nobody is looking at is exactly the kind
    // of work this application does not do.
    QCOMPARE(preview.activeLine(), where);
}

void TestStylePreview::drawsTheStyleItIsGiven() {
    StylePreview preview;

    StyleDocument document = StyleDocument::defaults();
    QVERIFY(document.setValue(QStringLiteral("lyrics"), QStringLiteral("fontSizePx"), 52));
    preview.setStyle(document.toJson());

    // The same document the desktop is drawing, so what is judged in the
    // editor is the thing itself.
    QCOMPARE(preview.lyrics()->style()->lyrics().value(QStringLiteral("fontSizePx")).toInt(), 52);
}

void TestStylePreview::drawsTheWallpaperUnderneath() {
    StylePreview preview;
    QSignalSpy spy(&preview, &StylePreview::showWallpaperChanged);

    const QUrl wallpaper = QUrl::fromLocalFile(QStringLiteral("/placeholder/wallpaper.png"));
    preview.setWallpaper(wallpaper, QColor(0x20, 0x30, 0x40));

    // Not until asked for: a photograph of many megapixels is slow to
    // decode, and the window opens without it. The desktop's colour is
    // there all the same.
    QVERIFY(!preview.showsWallpaper());
    QVERIFY(preview.lyrics()->wallpaperUrl().isEmpty());
    QCOMPARE(preview.lyrics()->desktopColor(), QColor(0x20, 0x30, 0x40));

    // Asked for, the user's own picture: choosing a colour over a grey
    // rectangle tells you nothing about how it will look over theirs.
    preview.setShowWallpaper(true);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(preview.lyrics()->wallpaperUrl(), wallpaper);

    // And gone again.
    preview.setShowWallpaper(false);
    QVERIFY(preview.lyrics()->wallpaperUrl().isEmpty());
}

void TestStylePreview::knowsHowBigTheRealScreenIs() {
    StylePreview preview;
    QSignalSpy spy(&preview, &StylePreview::screenSizeChanged);
    QVERIFY(spy.isValid());

    preview.setScreenSize(QSize(2560, 1440));

    // Every number in a document is in pixels of the real screen, so the
    // preview has to be drawn at that size and scaled down as a whole.
    QCOMPARE(preview.screenSize(), QSize(2560, 1440));
    QCOMPARE(spy.count(), 1);

    preview.setScreenSize(QSize());
    QCOMPARE(preview.screenSize(), QSize(2560, 1440));
}

QTEST_MAIN(TestStylePreview)

#include "tst_style_preview.moc"
