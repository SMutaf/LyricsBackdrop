#include "app/style_property_model.h"

#include "style/property_schema.h"

namespace lw::app {
namespace {

// The name the QML switches on to decide which control to build. One word per
// kind, so adding a kind is adding a case there and a row here.
[[nodiscard]] QString nameOfType(style::PropertyType type) {
    switch (type) {
    case style::PropertyType::Bool:
        return QStringLiteral("bool");
    case style::PropertyType::Int:
        return QStringLiteral("int");
    case style::PropertyType::Real:
        return QStringLiteral("real");
    case style::PropertyType::Color:
        return QStringLiteral("color");
    case style::PropertyType::Enum:
        return QStringLiteral("enum");
    case style::PropertyType::Text:
        return QStringLiteral("text");
    }

    return QStringLiteral("text");
}

}  // namespace

StylePropertyModel::StylePropertyModel(QObject* parent) : QAbstractListModel(parent) {}

int StylePropertyModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant StylePropertyModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }

    const Row& row = m_rows.at(index.row());

    switch (role) {
    case LayerIdRole:
        return row.layerId;
    case LayerLabelRole:
        return row.layerLabel;
    case KeyRole:
        return row.key;
    case TypeRole:
        return row.type;
    case ControlRole:
        return row.control;
    case LabelRole:
        return row.label;
    case UnitRole:
        return row.unit;
    case OptionsRole:
        return row.options;
    case MinimumRole:
        return row.minimum;
    case MaximumRole:
        return row.maximum;
    case StepRole:
        return row.step;
    case ValueRole:
        return row.value;
    case IsDefaultRole:
        return row.isDefault;
    default:
        return {};
    }
}

QHash<int, QByteArray> StylePropertyModel::roleNames() const {
    return {
        {LayerIdRole, QByteArrayLiteral("layerId")},
        {LayerLabelRole, QByteArrayLiteral("layerLabel")},
        {KeyRole, QByteArrayLiteral("key")},
        {TypeRole, QByteArrayLiteral("type")},
        {ControlRole, QByteArrayLiteral("control")},
        {LabelRole, QByteArrayLiteral("label")},
        {UnitRole, QByteArrayLiteral("unit")},
        {OptionsRole, QByteArrayLiteral("options")},
        {MinimumRole, QByteArrayLiteral("minimum")},
        {MaximumRole, QByteArrayLiteral("maximum")},
        {StepRole, QByteArrayLiteral("step")},
        {ValueRole, QByteArrayLiteral("value")},
        {IsDefaultRole, QByteArrayLiteral("isDefault")},
    };
}

void StylePropertyModel::rebuild(const style::StyleDocument& document, const QString& group) {
    beginResetModel();

    m_rows.clear();

    // Layers in the order they are drawn, properties in the order the schema
    // declares them, so the panel reads the same way twice running.
    for (const style::StyleLayer& layer : document.layers()) {
        const style::LayerSchema* schema = style::styleSchema().layer(layer.type);
        if (schema == nullptr) {
            continue;
        }

        for (const style::PropertySpec& spec : schema->properties) {
            if (spec.group != group) {
                continue;
            }

            Row row;
            row.layerId = layer.id;
            row.layerLabel = schema->label;
            row.key = spec.key;
            row.type = nameOfType(spec.type);
            row.control = spec.control;
            row.label = spec.label;
            row.unit = spec.unit;
            row.options = spec.options;
            row.minimum = spec.minimum;
            row.maximum = spec.maximum;
            row.step = spec.step;
            row.value = document.value(layer.id, spec.key);
            row.isDefault = document.isDefault(layer.id, spec.key);
            m_rows.append(row);
        }
    }

    endResetModel();
}

void StylePropertyModel::refresh(const style::StyleDocument& document) {
    for (int index = 0; index < m_rows.size(); ++index) {
        Row& row = m_rows[index];

        const QVariant value = document.value(row.layerId, row.key);
        const bool isDefault = document.isDefault(row.layerId, row.key);
        if (row.value == value && row.isDefault == isDefault) {
            continue;
        }

        row.value = value;
        row.isDefault = isDefault;

        const QModelIndex changed = this->index(index);
        emit dataChanged(changed, changed, {ValueRole, IsDefaultRole});
    }
}

}  // namespace lw::app
