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
    case StartsHeadingRole:
        return row.startsHeading;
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
        {StartsHeadingRole, QByteArrayLiteral("startsHeading")},
    };
}

bool layerInScope(const QString& layerId, const QString& scope) {
    const bool words = layerId == QString::fromUtf8(style::kLyricsLayerId) ||
                       layerId == QString::fromUtf8(style::kBackgroundLayerId);
    if (scope == QStringLiteral("words")) {
        return words;
    }
    if (scope == QStringLiteral("scene")) {
        return !words;
    }
    return true;
}

void StylePropertyModel::rebuild(const style::StyleDocument& document, const QString& group,
                                 const QString& scope) {
    m_group = group;
    m_scope = scope;

    beginResetModel();

    m_rows.clear();

    // Layers in the order they are drawn, properties in the order the schema
    // declares them, so the panel reads the same way twice running.
    for (const style::StyleLayer& layer : document.layers()) {
        const style::LayerSchema* schema = style::styleSchema().layer(layer.type);
        if (schema == nullptr || !layerInScope(layer.id, m_scope)) {
            continue;
        }

        const QVariantMap values = document.resolved(layer.id);

        for (const style::PropertySpec& spec : schema->properties) {
            if (spec.group != group) {
                continue;
            }

            // A setting that belongs to a choice nobody made is a setting
            // that would do nothing: the caret while the words are not being
            // typed out, the bounce while nothing pops in.
            if (!spec.appliesTo(values)) {
                continue;
            }

            Row row;
            row.layerId = layer.id;
            // A heading of the property's own where the group has more
            // than one kind of thing in it, else the layer it is on.
            row.layerLabel = spec.section.isEmpty() ? schema->label : spec.section;
            row.key = spec.key;
            row.type = nameOfType(spec.type);
            row.control = spec.controlFor(values);
            row.label = spec.labelFor(values);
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

    // A property with no row of its own -- chosen from cards, or dragged on
    // the preview -- goes under the heading of the next one that has a row,
    // so it never leaves a heading over nothing; with none at all, under no
    // heading.
    for (int index = static_cast<int>(m_rows.size()) - 1; index >= 0; --index) {
        Row& row = m_rows[index];
        if (row.control != QStringLiteral("cards") && row.control != QStringLiteral("canvas")) {
            continue;
        }
        QString heading;
        for (int next = index + 1; next < m_rows.size(); ++next) {
            if (m_rows.at(next).layerId == row.layerId) {
                heading = m_rows.at(next).layerLabel;
                break;
            }
        }
        row.layerLabel = heading;
    }

    // A heading over the first row of each run that has one, and only where
    // there is more than one run: a section that is all one thing needs no
    // heading inside it.
    QStringList headings;
    for (const Row& row : m_rows) {
        if (!row.layerLabel.isEmpty() && !headings.contains(row.layerLabel)) {
            headings.append(row.layerLabel);
        }
    }
    QString previous;
    for (Row& row : m_rows) {
        row.startsHeading = headings.size() > 1 && !row.layerLabel.isEmpty() && row.layerLabel != previous;
        previous = row.layerLabel;
    }

    endResetModel();
    emit summaryChanged();
}

int StylePropertyModel::changedCount() const {
    int changed = 0;
    for (const Row& row : m_rows) {
        // What is picked from the gallery or dragged on the preview has no
        // row here, so it is not counted as a change the section holds.
        if (!row.isDefault && row.control != QStringLiteral("canvas") &&
            row.control != QStringLiteral("cards")) {
            ++changed;
        }
    }
    return changed;
}

QString StylePropertyModel::summary() const {
    QStringList names;
    for (const Row& row : m_rows) {
        if (row.control == QStringLiteral("canvas") || row.control == QStringLiteral("cards") ||
            names.contains(row.label)) {
            continue;
        }
        names.append(row.label);
    }
    return names.join(QStringLiteral(" · "));
}

// Which properties belong in the open category, for the document as it is
// now. A setting that depends on a choice comes and goes with it.
QStringList StylePropertyModel::keysFor(const style::StyleDocument& document) const {
    QStringList keys;

    for (const style::StyleLayer& layer : document.layers()) {
        const style::LayerSchema* schema = style::styleSchema().layer(layer.type);
        if (schema == nullptr || !layerInScope(layer.id, m_scope)) {
            continue;
        }

        const QVariantMap values = document.resolved(layer.id);

        for (const style::PropertySpec& spec : schema->properties) {
            if (spec.group == m_group && spec.appliesTo(values)) {
                keys.append(layer.id + QLatin1Char('.') + spec.key + QLatin1Char('|') + spec.labelFor(values) +
                            QLatin1Char('|') + spec.controlFor(values));
            }
        }
    }

    return keys;
}

void StylePropertyModel::refresh(const style::StyleDocument& document) {
    // The rows are kept across an edit so that a control being dragged
    // survives its own effect. That holds only while the same rows belong:
    // choosing a style the caret does not apply to takes a row away, and
    // one with a single line renames the colour of the line being sung.
    QStringList held;
    held.reserve(m_rows.size());
    for (const Row& row : m_rows) {
        held.append(row.layerId + QLatin1Char('.') + row.key + QLatin1Char('|') + row.label + QLatin1Char('|') +
                    row.control);
    }

    if (held != keysFor(document)) {
        rebuild(document, m_group, m_scope);
        return;
    }

    bool anyChanged = false;
    for (int index = 0; index < m_rows.size(); ++index) {
        Row& row = m_rows[index];

        const QVariant value = document.value(row.layerId, row.key);
        const bool isDefault = document.isDefault(row.layerId, row.key);
        if (row.value == value && row.isDefault == isDefault) {
            continue;
        }

        anyChanged = anyChanged || row.isDefault != isDefault;
        row.value = value;
        row.isDefault = isDefault;

        const QModelIndex changed = this->index(index);
        emit dataChanged(changed, changed, {ValueRole, IsDefaultRole});
    }

    if (anyChanged) {
        emit summaryChanged();
    }
}

}  // namespace lw::app
