#include "style/style_document.h"

#include "style/property_schema.h"

#include <QColor>
#include <QJsonArray>
#include <QJsonValue>

#include <algorithm>

namespace lw::style {
namespace {

const QString kVersionKey = QStringLiteral("schemaVersion");
const QString kNameKey = QStringLiteral("name");
const QString kLayersKey = QStringLiteral("layers");
const QString kIdKey = QStringLiteral("id");
const QString kTypeKey = QStringLiteral("type");
const QString kEnabledKey = QStringLiteral("enabled");
const QString kPropertiesKey = QStringLiteral("properties");

// Properties that used to exist and no longer do.
//
// A file written by an older version mentions them, and there is nothing
// wrong with that file: the thing they described is gone, not broken. They
// are dropped without a word, where a property nobody ever declared is
// dropped with one.
[[nodiscard]] bool wasRetired(const QString& key) {
    static const QStringList retired = {
        // The lyrics kept off the desktop's icon columns and the taskbar
        // until the user said where the words go instead.
        QStringLiteral("safeAreaLeftPx"),
        QStringLiteral("safeAreaTopPx"),
        QStringLiteral("safeAreaRightPx"),
        QStringLiteral("safeAreaBottomPx"),
        QStringLiteral("avoidIcons"),
    };

    return retired.contains(key);
}

void note(QStringList* problems, const QString& problem) {
    if (problems != nullptr) {
        problems->append(problem);
    }
}

// Colours are written as text so that a theme file can be read and edited by
// hand. The alpha is only written when there is one, which keeps the common
// case to the familiar six digits.
[[nodiscard]] QJsonValue toJsonValue(const PropertySpec& spec, const QVariant& value) {
    switch (spec.type) {
    case PropertyType::Bool:
        return value.toBool();
    case PropertyType::Int:
        return value.toInt();
    case PropertyType::Real:
        return value.toDouble();
    case PropertyType::Color: {
        const QColor color = value.value<QColor>();
        return color.alpha() == 255 ? color.name(QColor::HexRgb) : color.name(QColor::HexArgb);
    }
    case PropertyType::Enum:
    case PropertyType::Text:
        return value.toString();
    }

    return {};
}

// A JSON value as the variant the schema will be asked to read. Nothing is
// interpreted here: a string stays a string, so that a string where a number
// belongs is refused rather than parsed.
[[nodiscard]] QVariant fromJsonValue(const QJsonValue& value) {
    switch (value.type()) {
    case QJsonValue::Bool:
        return value.toBool();
    case QJsonValue::Double:
        return value.toDouble();
    case QJsonValue::String:
        return value.toString();
    default:
        return {};
    }
}

}  // namespace

StyleDocument StyleDocument::defaults() {
    StyleDocument document;
    document.m_name = QStringLiteral("Default");

    for (const LayerSchema& schema : styleSchema().layers()) {
        StyleLayer layer;
        layer.id = schema.type;
        layer.type = schema.type;
        document.m_layers.append(layer);
    }

    return document;
}

QString StyleDocument::name() const {
    return m_name;
}

void StyleDocument::setName(const QString& name) {
    m_name = name;
}

const QList<StyleLayer>& StyleDocument::layers() const {
    return m_layers;
}

StyleLayer* StyleDocument::findLayer(const QString& layerId) {
    const auto found =
        std::find_if(m_layers.begin(), m_layers.end(), [&layerId](const StyleLayer& layer) {
            return layer.id == layerId;
        });
    return found == m_layers.end() ? nullptr : &*found;
}

const StyleLayer* StyleDocument::findLayer(const QString& layerId) const {
    const auto found =
        std::find_if(m_layers.cbegin(), m_layers.cend(), [&layerId](const StyleLayer& layer) {
            return layer.id == layerId;
        });
    return found == m_layers.cend() ? nullptr : &*found;
}

bool StyleDocument::hasLayer(const QString& layerId) const {
    return findLayer(layerId) != nullptr;
}

QStringList StyleDocument::layerIds() const {
    QStringList ids;
    ids.reserve(m_layers.size());
    for (const StyleLayer& layer : m_layers) {
        ids.append(layer.id);
    }
    return ids;
}

QVariantMap StyleDocument::resolved(const QString& layerId) const {
    const StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr) {
        return {};
    }

    const LayerSchema* schema = styleSchema().layer(layer->type);
    if (schema == nullptr) {
        return {};
    }

    QVariantMap values = schema->defaults();
    for (auto entry = layer->values.constBegin(); entry != layer->values.constEnd(); ++entry) {
        values.insert(entry.key(), entry.value());
    }
    return values;
}

QVariant StyleDocument::value(const QString& layerId, const QString& key) const {
    const StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr) {
        return {};
    }

    const LayerSchema* schema = styleSchema().layer(layer->type);
    if (schema == nullptr) {
        return {};
    }

    const PropertySpec* spec = schema->property(key);
    if (spec == nullptr) {
        return {};
    }

    return layer->values.value(key, spec->defaultValue);
}

bool StyleDocument::setValue(const QString& layerId, const QString& key, const QVariant& value) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr) {
        return false;
    }

    const LayerSchema* schema = styleSchema().layer(layer->type);
    if (schema == nullptr) {
        return false;
    }

    const PropertySpec* spec = schema->property(key);
    if (spec == nullptr) {
        return false;
    }

    const QVariant held = spec->coerce(value);
    if (!held.isValid()) {
        return false;
    }

    const QVariant current = layer->values.value(key, spec->defaultValue);
    if (current == held) {
        return false;
    }

    // Stored as nothing at all when it is the default, so that setting a
    // property back to how it started leaves the document as it started.
    if (held == spec->defaultValue) {
        layer->values.remove(key);
    } else {
        layer->values.insert(key, held);
    }

    return true;
}

bool StyleDocument::resetValue(const QString& layerId, const QString& key) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr) {
        return false;
    }

    return layer->values.remove(key) > 0;
}

bool StyleDocument::resetLayer(const QString& layerId) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr || (layer->values.isEmpty() && layer->enabled)) {
        return false;
    }

    layer->values.clear();
    layer->enabled = true;
    return true;
}

bool StyleDocument::isDefault(const QString& layerId, const QString& key) const {
    const StyleLayer* layer = findLayer(layerId);
    return layer == nullptr || !layer->values.contains(key);
}

bool StyleDocument::isLayerEnabled(const QString& layerId) const {
    const StyleLayer* layer = findLayer(layerId);
    return layer != nullptr && layer->enabled;
}

bool StyleDocument::setLayerEnabled(const QString& layerId, bool enabled) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr || layer->enabled == enabled) {
        return false;
    }

    layer->enabled = enabled;
    return true;
}

QJsonObject StyleDocument::toJson() const {
    QJsonArray layers;

    for (const StyleLayer& layer : m_layers) {
        const LayerSchema* schema = styleSchema().layer(layer.type);

        QJsonObject properties;
        for (auto entry = layer.values.constBegin(); entry != layer.values.constEnd(); ++entry) {
            const PropertySpec* spec = schema == nullptr ? nullptr : schema->property(entry.key());
            if (spec == nullptr) {
                continue;
            }
            properties.insert(entry.key(), toJsonValue(*spec, entry.value()));
        }

        QJsonObject object;
        object.insert(kIdKey, layer.id);
        object.insert(kTypeKey, layer.type);
        object.insert(kEnabledKey, layer.enabled);
        object.insert(kPropertiesKey, properties);
        layers.append(object);
    }

    QJsonObject object;
    object.insert(kVersionKey, kSchemaVersion);
    object.insert(kNameKey, m_name);
    object.insert(kLayersKey, layers);
    return object;
}

StyleDocument StyleDocument::fromJson(const QJsonObject& object, QStringList* problems) {
    const int version = schemaVersionOf(object);
    if (version > kSchemaVersion) {
        // Read as far as it can be. Whoever owns the file decides whether to
        // write over it; this only says that something in it is newer.
        note(problems,
             QStringLiteral("written by a newer version (%1, this build reads %2)")
                 .arg(version)
                 .arg(kSchemaVersion));
    }

    const StyleDocument fallback = defaults();

    StyleDocument document;
    document.m_name =
        object.value(kNameKey).isString() ? object.value(kNameKey).toString() : fallback.m_name;

    // Layers are taken in the order the file lists them, because that order
    // is the order they are drawn in.
    for (const QJsonValue& entry : object.value(kLayersKey).toArray()) {
        if (!entry.isObject()) {
            note(problems, QStringLiteral("a layer that is not an object was dropped"));
            continue;
        }

        const QJsonObject source = entry.toObject();
        const QString type = source.value(kTypeKey).toString();
        const QString id = source.value(kIdKey).toString(type);

        const LayerSchema* schema = styleSchema().layer(type);
        if (schema == nullptr) {
            note(problems, QStringLiteral("unknown layer type \"%1\" was dropped").arg(type));
            continue;
        }

        if (document.hasLayer(id)) {
            note(problems, QStringLiteral("a second layer called \"%1\" was dropped").arg(id));
            continue;
        }

        StyleLayer layer;
        layer.id = id;
        layer.type = type;
        layer.enabled = source.value(kEnabledKey).toBool(true);

        const QJsonObject properties = source.value(kPropertiesKey).toObject();
        for (auto property = properties.constBegin(); property != properties.constEnd();
             ++property) {
            const PropertySpec* spec = schema->property(property.key());
            if (spec == nullptr) {
                if (!wasRetired(property.key())) {
                    note(problems,
                         QStringLiteral("unknown property \"%1.%2\" was dropped")
                             .arg(id, property.key()));
                }
                continue;
            }

            const QVariant given = fromJsonValue(property.value());
            const QVariant held = spec->coerce(given);
            if (!held.isValid()) {
                note(problems,
                     QStringLiteral("\"%1.%2\" could not be read and kept its default")
                         .arg(id, property.key()));
                continue;
            }

            if (spec->isNumeric() && given.toDouble() != held.toDouble()) {
                note(problems,
                     QStringLiteral("\"%1.%2\" was outside its range and was brought back into it")
                         .arg(id, property.key()));
            }

            if (held != spec->defaultValue) {
                layer.values.insert(property.key(), held);
            }
        }

        document.m_layers.append(layer);
    }

    // A file may mention one layer and say nothing about the others, in the
    // same way that it may mention one property. The rest arrive at their
    // defaults rather than missing.
    for (const StyleLayer& missing : fallback.m_layers) {
        const auto present = std::find_if(
            document.m_layers.cbegin(),
            document.m_layers.cend(),
            [&missing](const StyleLayer& layer) { return layer.type == missing.type; });
        if (present == document.m_layers.cend()) {
            document.m_layers.append(missing);
        }
    }

    return document;
}

int schemaVersionOf(const QJsonObject& object) {
    const QJsonValue value = object.value(kVersionKey);
    return value.isDouble() ? value.toInt() : 0;
}

}  // namespace lw::style
