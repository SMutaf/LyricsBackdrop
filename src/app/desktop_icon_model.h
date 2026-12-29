#pragma once

#include "platform/i_desktop_icons.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QVariant>

namespace lw::app {

// The desktop's icons as the preview draws them.
//
// Each row is where one icon is on the real screen and what it looks like.
// The preview draws the screen at its real size and scales the whole thing
// down, so an icon is drawn where it really is. Windows gives that in real
// pixels, and the preview's screen is measured the way Qt measures it, which
// is not the same where the desktop is set to show everything larger.
//
// The pictures travel as data rather than through an image provider, which
// keeps them owned by this model and alive exactly as long as the rows are.
// There are a couple of dozen of them at most, and a desktop icon is small.
class DesktopIconModel : public QAbstractListModel {
    Q_OBJECT

    // False while there is nothing to draw, so the preview can say why it is
    // showing none rather than leaving a switch that appears to do nothing.
    Q_PROPERTY(bool any READ any NOTIFY anyChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,

        // The icon's room on the real screen, in real pixels.
        XRole,
        YRole,
        WidthRole,
        HeightRole,

        // The picture, as something QML can put in an Image source. Empty
        // when the shell would not give one up.
        ImageRole,
    };

    explicit DesktopIconModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // Whatever the platform last read. The source is not kept: this holds
    // rows, and reading them is somebody else's job. `scale` is how many real
    // pixels one of Qt's is.
    void setIcons(const QList<platform::DesktopIcon>& icons, qreal scale = 1.0);

    [[nodiscard]] bool any() const;

signals:
    void anyChanged();

private:
    struct Row {
        QString name;
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;
        QString image;
    };

    QList<Row> m_rows;
};

}  // namespace lw::app
