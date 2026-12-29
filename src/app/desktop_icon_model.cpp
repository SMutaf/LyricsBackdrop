#include "app/desktop_icon_model.h"

#include <QBuffer>
#include <QByteArray>
#include <QImage>
#include <QLatin1String>

namespace lw::app {
namespace {

// A picture as something QML will take as an image source. Written out once,
// when the icons are read, rather than every time a row is drawn.
[[nodiscard]] QString asSource(const QImage& image) {
    if (image.isNull()) {
        return {};
    }

    QByteArray bytes;
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) {
        return {};
    }

    return QLatin1String("data:image/png;base64,") + QString::fromLatin1(bytes.toBase64());
}

}  // namespace

DesktopIconModel::DesktopIconModel(QObject* parent) : QAbstractListModel(parent) {}

int DesktopIconModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant DesktopIconModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }

    const Row& row = m_rows.at(index.row());

    switch (role) {
    case NameRole:
        return row.name;
    case XRole:
        return row.x;
    case YRole:
        return row.y;
    case WidthRole:
        return row.width;
    case HeightRole:
        return row.height;
    case ImageRole:
        return row.image;
    default:
        return {};
    }
}

QHash<int, QByteArray> DesktopIconModel::roleNames() const {
    return {
        {NameRole, QByteArrayLiteral("name")},
        // Not x, y, width and height: a delegate is an item, an item has
        // those already, and a required property cannot shadow one.
        {XRole, QByteArrayLiteral("cellX")},
        {YRole, QByteArrayLiteral("cellY")},
        {WidthRole, QByteArrayLiteral("cellWidth")},
        {HeightRole, QByteArrayLiteral("cellHeight")},
        {ImageRole, QByteArrayLiteral("image")},
    };
}

void DesktopIconModel::setIcons(const QList<platform::DesktopIcon>& icons, qreal scale) {
    const bool had = any();
    const auto scaled = [scale](int pixels) { return qRound(pixels / (scale > 0.0 ? scale : 1.0)); };

    beginResetModel();

    m_rows.clear();
    m_rows.reserve(icons.size());

    for (const platform::DesktopIcon& icon : icons) {
        Row row;
        row.name = icon.name;
        row.x = scaled(icon.cell.x());
        row.y = scaled(icon.cell.y());
        row.width = scaled(icon.cell.width());
        row.height = scaled(icon.cell.height());
        row.image = asSource(icon.image);

        m_rows.append(row);
    }

    endResetModel();

    if (had != any()) {
        emit anyChanged();
    }
}

bool DesktopIconModel::any() const {
    return !m_rows.isEmpty();
}

}  // namespace lw::app
