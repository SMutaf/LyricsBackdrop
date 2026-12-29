#include "core/enums.h"
#include "core/i_rhythm_source.h"
#include "core/lyrics_document.h"
#include "state/in_process_state_source.h"
#include "state/lyrics_state_publisher.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "view/lyrics_view_model.h"
#include "view/qml_types.h"
#include "view/spectrum_item.h"

#include <QImage>
#include <QList>
#include <QObject>
#include <QPointF>
#include <QQuickItem>
#include <QQuickView>
#include <QRectF>
#include <QSGRendererInterface>
#include <QString>
#include <QTest>
#include <QUrl>
#include <QVariant>

#include <cmath>
#include <memory>

using lw::style::StyleDocument;

namespace {

constexpr int kViewWidth = 1280;
constexpr int kViewHeight = 720;

// What a taskbar leaves: the screen, less a strip along the bottom.
constexpr int kTaskbarHeight = 48;

// Music, as the view's scene is handed it.
class Speakers final : public lw::core::IRhythmSource {
public:
    void play() {
        lw::core::RhythmFrame frame;
        frame.bass = 0.9;
        frame.mid = 0.6;
        frame.treble = 0.4;

        // A spectrum with something going on in it rather than a smooth
        // slope: a row of bars all the same height says nothing about
        // whether the bars follow what they are given.
        for (int bin = 0; bin < 24; ++bin) {
            const qreal along = static_cast<qreal>(bin) / 23.0;
            const qreal slope = 0.9 - 0.55 * along;
            const qreal shape = 0.55 + 0.45 * std::sin(bin * 0.9);

            frame.bins.append(slope * shape);
        }

        setFrame(frame);
        setActive(true);
    }

    void stop() {
        setActive(false);
    }
};

void collect(QQuickItem* item, const QString& type, QList<QQuickItem*>& found) {
    if (item == nullptr) {
        return;
    }

    if (QString::fromUtf8(item->metaObject()->className()).contains(type)) {
        found.append(item);
    }

    for (QQuickItem* child : item->childItems()) {
        collect(child, type, found);
    }
}

}  // namespace

// The row of bars, drawn: where it sits and what it does while something is
// playing.
class TestSpectrumView : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void standsOnTheRoomTheDesktopLeaves();
    void spansTheScreenLessItsMargins();
    void movesWhileSomethingIsPlaying();
    void standsStillWhenNothingIs();
    void isStillThereWhenNothingIsPlaying();
    void drawsEveryStyleTheSchemaOffers_data();
    void drawsEveryStyleTheSchemaOffers();
    void drawsEveryLookTheSchemaOffers_data();
    void drawsEveryLookTheSchemaOffers();
    void fillsTheWidthWhateverTheCount_data();
    void fillsTheWidthWhateverTheCount();
    void leavesNoGapAtTheEndsWhenAskedForNone();
    void handsTheRowItsGapRatio();

private:
    void show(const StyleDocument& document);
    [[nodiscard]] QQuickItem* bars() const;
    [[nodiscard]] bool hasGraphicsCard() const;

    std::unique_ptr<lw::state::LyricsStatePublisher> m_publisher;
    std::unique_ptr<lw::state::InProcessStateSource> m_source;
    std::unique_ptr<lw::view::LyricsViewModel> m_model;
    std::unique_ptr<Speakers> m_speakers;
    std::unique_ptr<QQuickView> m_view;
};

void TestSpectrumView::initTestCase() {
    lw::view::registerQmlTypes();
}

void TestSpectrumView::init() {
    m_publisher = std::make_unique<lw::state::LyricsStatePublisher>();
    m_source = std::make_unique<lw::state::InProcessStateSource>(*m_publisher);
    m_model = std::make_unique<lw::view::LyricsViewModel>(*m_source);
    m_speakers = std::make_unique<Speakers>();

    m_model->setRhythmSource(m_speakers.get());

    // A screen with a taskbar along the bottom of it.
    m_model->setAvailableArea(QRectF(0, 0, kViewWidth, kViewHeight - kTaskbarHeight));

    m_publisher->setPlaybackState(lw::core::PlaybackState::Playing);
    m_publisher->setLyrics(lw::core::LyricsDocument::synced(
        {{0, QStringLiteral("First line of the placeholder song")}}));
}

void TestSpectrumView::cleanup() {
    m_view.reset();
    m_model.reset();
    m_speakers.reset();
    m_source.reset();
    m_publisher.reset();
}

void TestSpectrumView::show(const StyleDocument& document) {
    m_publisher->setStyle(document.toJson());

    m_view = std::make_unique<QQuickView>();
    m_view->setInitialProperties(
        {{QStringLiteral("lyrics"), QVariant::fromValue(static_cast<QObject*>(m_model.get()))}});
    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    // Dark behind it, as a desktop would be: the window's own colour is
    // white, which white bars cannot be told apart from.
    m_view->setColor(Qt::black);
    m_view->resize(kViewWidth, kViewHeight);
    m_view->setSource(QUrl(QStringLiteral("qrc:/lw/view/LyricsView.qml")));

    QVERIFY2(
        m_view->status() != QQuickView::Error,
        qPrintable(m_view->errors().isEmpty() ? QString{} : m_view->errors().first().toString()));

    m_view->show();

    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());
}

// The bars are shapes of their own, which only a graphics card draws: Qt's
// software renderer, all there is offscreen, leaves them out.
bool TestSpectrumView::hasGraphicsCard() const {
    return QSGRendererInterface::isApiRhiBased(m_view->rendererInterface()->graphicsApi());
}

QQuickItem* TestSpectrumView::bars() const {
    // The row as it is drawn: the light one in one of its looks, or the
    // plain bars. Both are there; only one of them is shown.
    QList<QQuickItem*> found;
    collect(m_view == nullptr ? nullptr : m_view->rootObject(), QStringLiteral("Spectrum"), found);

    for (QQuickItem* item : found) {
        if (item->isVisible()) {
            return item;
        }
    }
    return found.isEmpty() ? nullptr : found.first();
}

void TestSpectrumView::standsOnTheRoomTheDesktopLeaves() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kSpectrumType)).isEmpty());

    show(document);

    QQuickItem* row = bars();
    QVERIFY(row != nullptr);

    // Standing on the taskbar rather than under it or on the bottom of the
    // screen, which is where the room the desktop leaves ends.
    const QPointF at = row->mapToItem(nullptr, QPointF(0, 0));
    QCOMPARE(at.y() + row->height(), static_cast<qreal>(kViewHeight - kTaskbarHeight));
}

void TestSpectrumView::spansTheScreenLessItsMargins() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    QVERIFY(document.setValue(id, QStringLiteral("sideMargin"), 0.1));
    QVERIFY(document.setValue(id, QStringLiteral("height"), 0.2));

    show(document);

    QQuickItem* row = bars();
    QVERIFY(row != nullptr);

    QCOMPARE(row->width(), kViewWidth * 0.8);
    QCOMPARE(row->height(), kViewHeight * 0.2);

    const QPointF at = row->mapToItem(nullptr, QPointF(0, 0));
    QCOMPARE(at.x(), kViewWidth * 0.1);
}

void TestSpectrumView::movesWhileSomethingIsPlaying() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kSpectrumType)).isEmpty());

    show(document);
    m_speakers->play();

    QQuickItem* row = bars();
    QVERIFY(row != nullptr);

    // The bars arrive from the model frame by frame, so this is a matter of
    // waiting rather than of telling them to move.
    QTRY_VERIFY_WITH_TIMEOUT(!row->property("levels").value<QList<qreal>>().isEmpty(), 3000);

    const auto anythingUp = [row] {
        for (const qreal level : row->property("levels").value<QList<qreal>>()) {
            if (level > 0.2) {
                return true;
            }
        }
        return false;
    };

    QTRY_VERIFY_WITH_TIMEOUT(anythingUp(), 3000);
}

void TestSpectrumView::standsStillWhenNothingIs() {
    StyleDocument document = StyleDocument::defaults();
    QVERIFY(!document.addElement(QString::fromUtf8(lw::style::kSpectrumType)).isEmpty());

    show(document);

    // Nothing is listening, so after a moment nothing is moving and the
    // scene has stopped being drawn.
    QTRY_VERIFY_WITH_TIMEOUT(!m_model->style()->isMoving(), 4000);

    for (const qreal level : bars()->property("levels").value<QList<qreal>>()) {
        QCOMPARE(level, 0.0);
    }
}

void TestSpectrumView::isStillThereWhenNothingIsPlaying() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    QVERIFY(document.setValue(id, QStringLiteral("height"), 0.2));

    show(document);

    QQuickItem* row = bars();
    QVERIFY(row != nullptr);

    // Nothing has ever played, so every bar is down. A row that drew
    // nothing at all would be a theme that looks broken between songs, so
    // the bars lie down rather than leaving.
    QTRY_VERIFY_WITH_TIMEOUT(!row->property("levels").value<QList<qreal>>().isEmpty(), 3000);

    for (const qreal level : row->property("levels").value<QList<qreal>>()) {
        QCOMPARE(level, 0.0);
    }

    if (!hasGraphicsCard()) {
        QSKIP("No graphics card to draw it with.");
    }

    const QImage drawn = m_view->grabWindow();
    QVERIFY(!drawn.isNull());

    const QPointF at = row->mapToItem(nullptr, QPointF(0, 0));

    int lit = 0;
    for (int y = static_cast<int>(at.y()); y < at.y() + row->height(); ++y) {
        for (int x = static_cast<int>(at.x()); x < at.x() + row->width(); x += 2) {
            if (drawn.pixelColor(x, y) != drawn.pixelColor(2, 2)) {
                ++lit;
            }
        }
    }

    QVERIFY2(lit > 200, qPrintable(QString::number(lit)));
}

void TestSpectrumView::drawsEveryStyleTheSchemaOffers_data() {
    QTest::addColumn<QString>("barStyle");

    const lw::style::LayerSchema* layer =
        lw::style::styleSchema().layer(QString::fromUtf8(lw::style::kSpectrumType));
    QVERIFY(layer != nullptr);

    const lw::style::PropertySpec* spec = layer->property(QStringLiteral("barStyle"));
    QVERIFY(spec != nullptr);
    QVERIFY(spec->options.size() >= 4);

    for (const QString& style : spec->options) {
        QTest::newRow(qPrintable(style)) << style;
    }
}

void TestSpectrumView::drawsEveryStyleTheSchemaOffers() {
    QFETCH(QString, barStyle);

    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    // Setting a value that is already the default changes nothing, which
    // is what the default style is.
    QVERIFY(document.setValue(id, QStringLiteral("look"), QStringLiteral("bars")));
    QVERIFY(document.setValue(id, QStringLiteral("barStyle"), barStyle) ||
            barStyle == QStringLiteral("soft"));
    QVERIFY(document.setValue(id, QStringLiteral("height"), 0.3));
    QVERIFY(document.setValue(id, QStringLiteral("bars"), 24));

    show(document);
    m_speakers->play();

    QQuickItem* row = bars();
    QVERIFY(row != nullptr);
    QCOMPARE(row->property("barStyle").toString(), barStyle);

    if (!hasGraphicsCard()) {
        QSKIP("No graphics card to draw it with.");
    }

    // Whatever the style, something is drawn: a style the item does not
    // know would leave the row empty, and a row of nothing is the one
    // thing that looks the same as a row that is working.
    const auto painted = [this, row] {
        const QImage drawn = m_view->grabWindow();
        if (drawn.isNull()) {
            return 0;
        }

        const QPointF at = row->mapToItem(nullptr, QPointF(0, 0));

        int lit = 0;
        for (int y = static_cast<int>(at.y()); y < at.y() + row->height(); y += 2) {
            for (int x = static_cast<int>(at.x()); x < at.x() + row->width(); x += 2) {
                if (drawn.pixelColor(x, y) != drawn.pixelColor(0, 0)) {
                    ++lit;
                }
            }
        }

        return lit;
    };

    QTRY_VERIFY_WITH_TIMEOUT(painted() > 200, 3000);
}

void TestSpectrumView::drawsEveryLookTheSchemaOffers_data() {
    QTest::addColumn<QString>("look");

    const lw::style::LayerSchema* layer =
        lw::style::styleSchema().layer(QString::fromUtf8(lw::style::kSpectrumType));
    QVERIFY(layer != nullptr);

    const lw::style::PropertySpec* spec = layer->property(QStringLiteral("look"));
    QVERIFY(spec != nullptr);
    QVERIFY(spec->options.size() >= 5);
    QCOMPARE(spec->defaultValue.toString(), QStringLiteral("neon"));

    for (const QString& look : spec->options) {
        QTest::newRow(qPrintable(look)) << look;
    }
}

void TestSpectrumView::drawsEveryLookTheSchemaOffers() {
    QFETCH(QString, look);

    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    QVERIFY(document.setValue(id, QStringLiteral("look"), look) || look == QStringLiteral("neon"));
    QVERIFY(document.setValue(id, QStringLiteral("height"), 0.3));
    QVERIFY(document.setValue(id, QStringLiteral("bars"), 24));

    show(document);
    m_speakers->play();

    QQuickItem* row = bars();
    QVERIFY(row != nullptr);

    // Whichever look, the row is drawn by something and has the music.
    QTRY_VERIFY_WITH_TIMEOUT(!row->property("levels").value<QList<qreal>>().isEmpty(), 3000);

    if (!hasGraphicsCard()) {
        QSKIP("No graphics card to draw it with.");
    }

    const auto painted = [this, row] {
        const QImage drawn = m_view->grabWindow();
        if (drawn.isNull()) {
            return 0;
        }

        const QPointF at = row->mapToItem(nullptr, QPointF(0, 0));

        int lit = 0;
        for (int y = static_cast<int>(at.y()); y < at.y() + row->height(); y += 2) {
            for (int x = static_cast<int>(at.x()); x < at.x() + row->width(); x += 2) {
                if (drawn.pixelColor(x, y) != drawn.pixelColor(0, 0)) {
                    ++lit;
                }
            }
        }

        return lit;
    };

    QTRY_VERIFY_WITH_TIMEOUT(painted() > 200, 3000);
}

void TestSpectrumView::fillsTheWidthWhateverTheCount_data() {
    QTest::addColumn<int>("bars");

    // The fewest the schema allows, the row a theme gets by default, and
    // the most it allows.
    QTest::newRow("16") << 16;
    QTest::newRow("96") << 96;
    QTest::newRow("256") << 256;
}

void TestSpectrumView::fillsTheWidthWhateverTheCount() {
    QFETCH(int, bars);

    constexpr qreal kAcross = 1280.0;
    constexpr qreal kGapRatio = 0.3;

    const lw::view::BarLayout laid = lw::view::barLayout(kAcross, bars, kGapRatio);

    // The first bar starts against one edge and the last ends against the
    // other, with no part of a slot left over at either end.
    QCOMPARE(laid.leftOf(0), 0.0);
    QVERIFY2(std::abs(laid.rightOf(bars - 1) - kAcross) < 1e-6,
             qPrintable(QString::number(laid.rightOf(bars - 1))));

    // A bar and its gap together are what each bar has to itself, which is
    // the width shared out.
    const qreal pitch = kAcross / bars;
    QVERIFY2(laid.gapAcross < laid.barAcross, qPrintable(QString::number(laid.gapAcross)));
    QVERIFY2(std::abs(laid.gapAcross - pitch * kGapRatio) < 1e-9,
             qPrintable(QString::number(laid.gapAcross)));

    // And thin enough to be a bar rather than a smear, however many there
    // are of them.
    QVERIFY2(laid.barAcross >= lw::view::SpectrumItem::kThinnestBarPx,
             qPrintable(QString::number(laid.barAcross)));

    // Nothing overlaps: one bar ends before the next begins.
    for (int bar = 1; bar < bars; ++bar) {
        QVERIFY2(laid.leftOf(bar) >= laid.rightOf(bar - 1) - 1e-9,
                 qPrintable(QString::number(bar)));
    }
}

void TestSpectrumView::leavesNoGapAtTheEndsWhenAskedForNone() {
    constexpr qreal kAcross = 1000.0;
    const lw::view::BarLayout laid = lw::view::barLayout(kAcross, 50, 0.0);

    // No gap at all is a solid row, which is still the whole width.
    QCOMPARE(laid.gapAcross, 0.0);
    QCOMPARE(laid.barAcross, 20.0);
    QCOMPARE(laid.rightOf(49), kAcross);

    // And nothing to lay out is nothing rather than a division by zero.
    QCOMPARE(lw::view::barLayout(kAcross, 0, 0.3).barAcross, 0.0);
    QCOMPARE(lw::view::barLayout(0.0, 16, 0.3).barAcross, 0.0);
}

void TestSpectrumView::handsTheRowItsGapRatio() {
    StyleDocument document = StyleDocument::defaults();
    const QString id = document.addElement(QString::fromUtf8(lw::style::kSpectrumType));
    QVERIFY(document.setValue(id, QStringLiteral("bars"), 128));
    QVERIFY(document.setValue(id, QStringLiteral("gapRatio"), 0.45));

    show(document);

    QQuickItem* row = bars();
    QVERIFY(row != nullptr);

    QCOMPARE(row->property("gapRatio").toReal(), 0.45);
    QTRY_COMPARE_WITH_TIMEOUT(row->property("levels").value<QList<qreal>>().size(), 128, 3000);
}

QTEST_MAIN(TestSpectrumView)
#include "tst_spectrum_view.moc"
