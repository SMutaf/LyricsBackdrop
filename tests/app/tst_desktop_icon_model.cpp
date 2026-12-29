#include "app/desktop_icon_model.h"
#include "platform/i_desktop_icons.h"

#include <QHash>
#include <QImage>
#include <QList>
#include <QModelIndex>
#include <QObject>
#include <QRect>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QVariant>

using lw::app::DesktopIconModel;
using lw::platform::DesktopIcon;

namespace {

[[nodiscard]] DesktopIcon iconAt(const QString& name, const QRect& cell, bool withPicture) {
    DesktopIcon icon;
    icon.name = name;
    icon.cell = cell;

    if (withPicture) {
        QImage picture(16, 16, QImage::Format_ARGB32_Premultiplied);
        picture.fill(Qt::red);
        icon.image = picture;
    }

    return icon;
}

[[nodiscard]] QVariant roleOf(const DesktopIconModel& model, int row, int role) {
    return model.data(model.index(row, 0), role);
}

}  // namespace

// The desktop's icons as the preview reads them.
//
// Where they are comes from the shell and is the platform's business. What
// is asked here is that a row says enough to draw one, in the pixels of the
// real screen, with a picture QML will take as it stands.
class TestDesktopIconModel : public QObject {
    Q_OBJECT

private slots:
    void startsWithNothingToDraw();
    void offersARowPerIcon();
    void keepsTheRoomTheShellGaveEachOne();
    void putsThemWhereTheyAreWhenEverythingIsShownLarger();
    void handsOverThePictureAsSomethingToDraw();
    void saysNothingAboutAnIconWithNoPicture();
    void namesItsRolesForTheDelegate();
    void saysWhenThereAreSomeAndWhenThereAreNone();
    void replacesWhatItHadWhenTheDesktopChanges();
};

void TestDesktopIconModel::startsWithNothingToDraw() {
    const DesktopIconModel model;

    QCOMPARE(model.rowCount(), 0);
    QVERIFY(!model.any());
}

void TestDesktopIconModel::offersARowPerIcon() {
    DesktopIconModel model;
    model.setIcons({iconAt(QStringLiteral("First file"), QRect(0, 0, 75, 100), true),
                    iconAt(QStringLiteral("Second file"), QRect(0, 100, 75, 100), true)});

    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::NameRole).toString(), QStringLiteral("First file"));
    QCOMPARE(roleOf(model, 1, DesktopIconModel::NameRole).toString(),
             QStringLiteral("Second file"));
}

void TestDesktopIconModel::putsThemWhereTheyAreWhenEverythingIsShownLarger() {
    DesktopIconModel model;
    model.setIcons({iconAt(QStringLiteral("Somewhere"), QRect(150, 220, 75, 100), false)}, 1.25);

    QCOMPARE(roleOf(model, 0, DesktopIconModel::XRole).toInt(), 120);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::YRole).toInt(), 176);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::WidthRole).toInt(), 60);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::HeightRole).toInt(), 80);
}

void TestDesktopIconModel::keepsTheRoomTheShellGaveEachOne() {
    DesktopIconModel model;
    model.setIcons({iconAt(QStringLiteral("Somewhere"), QRect(150, 220, 75, 100), false)});

    // Pixels of the real screen, because the preview draws the screen at its
    // real size and scales the whole thing down.
    QCOMPARE(roleOf(model, 0, DesktopIconModel::XRole).toInt(), 150);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::YRole).toInt(), 220);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::WidthRole).toInt(), 75);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::HeightRole).toInt(), 100);
}

void TestDesktopIconModel::handsOverThePictureAsSomethingToDraw() {
    DesktopIconModel model;
    model.setIcons({iconAt(QStringLiteral("With a picture"), QRect(0, 0, 75, 100), true)});

    const QString source = roleOf(model, 0, DesktopIconModel::ImageRole).toString();

    // Carried as data rather than through an image provider, so the picture
    // is owned by the row and lives exactly as long as it does.
    QVERIFY(source.startsWith(QLatin1String("data:image/png;base64,")));
    QVERIFY(source.size() > 64);
}

void TestDesktopIconModel::saysNothingAboutAnIconWithNoPicture() {
    DesktopIconModel model;
    model.setIcons({iconAt(QStringLiteral("Bare"), QRect(0, 0, 75, 100), false)});

    // A name and no picture is worth a row: the name is what the desktop
    // shows underneath, and it is still where it is.
    QVERIFY(roleOf(model, 0, DesktopIconModel::ImageRole).toString().isEmpty());
    QCOMPARE(roleOf(model, 0, DesktopIconModel::NameRole).toString(), QStringLiteral("Bare"));
}

void TestDesktopIconModel::namesItsRolesForTheDelegate() {
    const DesktopIconModel model;
    const QHash<int, QByteArray> names = model.roleNames();

    // Not x, y, width and height: a delegate is an item and an item has
    // those already, so a required property could not be declared for them.
    QCOMPARE(names.value(DesktopIconModel::XRole), QByteArrayLiteral("cellX"));
    QCOMPARE(names.value(DesktopIconModel::YRole), QByteArrayLiteral("cellY"));
    QCOMPARE(names.value(DesktopIconModel::WidthRole), QByteArrayLiteral("cellWidth"));
    QCOMPARE(names.value(DesktopIconModel::HeightRole), QByteArrayLiteral("cellHeight"));
    QCOMPARE(names.value(DesktopIconModel::NameRole), QByteArrayLiteral("name"));
    QCOMPARE(names.value(DesktopIconModel::ImageRole), QByteArrayLiteral("image"));
}

void TestDesktopIconModel::saysWhenThereAreSomeAndWhenThereAreNone() {
    DesktopIconModel model;
    QSignalSpy spy(&model, &DesktopIconModel::anyChanged);
    QVERIFY(spy.isValid());

    model.setIcons({iconAt(QStringLiteral("Only one"), QRect(0, 0, 75, 100), false)});
    QVERIFY(model.any());
    QCOMPARE(spy.count(), 1);

    // A desktop with nothing on it is worth saying, so that the switch for
    // showing them is not left looking broken.
    model.setIcons({});
    QVERIFY(!model.any());
    QCOMPARE(spy.count(), 2);
}

void TestDesktopIconModel::replacesWhatItHadWhenTheDesktopChanges() {
    DesktopIconModel model;
    model.setIcons({iconAt(QStringLiteral("Before"), QRect(0, 0, 75, 100), false),
                    iconAt(QStringLiteral("Also before"), QRect(0, 100, 75, 100), false)});

    model.setIcons({iconAt(QStringLiteral("After"), QRect(300, 0, 75, 100), false)});

    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(roleOf(model, 0, DesktopIconModel::NameRole).toString(), QStringLiteral("After"));
    QCOMPARE(roleOf(model, 0, DesktopIconModel::XRole).toInt(), 300);
}

QTEST_MAIN(TestDesktopIconModel)

#include "tst_desktop_icon_model.moc"
