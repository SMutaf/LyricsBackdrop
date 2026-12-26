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
const QString kNameOfLayerKey = QStringLiteral("name");
const QString kReactionsKey = QStringLiteral("reactions");
const QString kReactionPropertyKey = QStringLiteral("property");
const QString kReactionSourceKey = QStringLiteral("source");
const QString kReactionBinKey = QStringLiteral("bin");
const QString kReactionAmountKey = QStringLiteral("amount");
const QString kReactionAttackKey = QStringLiteral("attackMs");
const QString kReactionReleaseKey = QStringLiteral("releaseMs");
const QString kReactionCurveKey = QStringLiteral("curve");

// Long enough for anything worth calling an envelope, and short enough that
// a mistyped number cannot stop a property ever coming back.
constexpr int kLongestEnvelopeMs = 10000;

void note(QStringList* problems, const QString& problem) {
    if (problems != nullptr) {
        problems->append(problem);
    }
}

[[nodiscard]] QJsonObject reactionToJson(const Reaction& reaction) {
    QJsonObject object;
    object.insert(kReactionPropertyKey, reaction.property);
    object.insert(kReactionSourceKey, nameOfSource(reaction.source));
    object.insert(kReactionAmountKey, reaction.amount);
    object.insert(kReactionAttackKey, reaction.attackMs);
    object.insert(kReactionReleaseKey, reaction.releaseMs);
    object.insert(kReactionCurveKey, nameOfCurve(reaction.curve));

    // Only when it means something, so a theme file is not full of bins
    // nobody chose.
    if (reaction.source == ReactionSource::Bin) {
        object.insert(kReactionBinKey, reaction.bin);
    }

    return object;
}

[[nodiscard]] Reaction reactionFromJson(const QJsonObject& object, QStringList* problems) {
    Reaction reaction;
    reaction.property = object.value(kReactionPropertyKey).toString();

    bool knownSource = false;
    reaction.source = sourceFromName(object.value(kReactionSourceKey).toString(), &knownSource);
    if (!knownSource) {
        note(problems,
             QStringLiteral("a reaction follows \"%1\", which nothing offers")
                 .arg(object.value(kReactionSourceKey).toString()));
    }

    bool knownCurve = false;
    reaction.curve = curveFromName(object.value(kReactionCurveKey).toString(), &knownCurve);
    if (!knownCurve && object.contains(kReactionCurveKey)) {
        note(problems, QStringLiteral("a reaction asks for a curve nothing offers"));
    }

    reaction.bin = std::clamp(object.value(kReactionBinKey).toInt(), 0, kMaximumBin);
    reaction.amount = object.value(kReactionAmountKey).toDouble();
    reaction.attackMs =
        std::clamp(object.value(kReactionAttackKey).toInt(40), 0, kLongestEnvelopeMs);
    reaction.releaseMs =
        std::clamp(object.value(kReactionReleaseKey).toInt(280), 0, kLongestEnvelopeMs);

    return reaction;
}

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

        // The strings were plucked by the music once, each ringing on its
        // own. They are one wave now, and nothing is plucked.
        QStringLiteral("sensitivity"),
        QStringLiteral("decayMs"),
        QStringLiteral("shimmer"),

        // A card's shadow could be set once. It was hard to see on any card
        // and is now the card's own.
        QStringLiteral("cardShadow"),
    };

    return retired.contains(key);
}

// Kinds of layer, and shaders, that came with the application once and no
// longer do. A layer of one, or that names one, has nothing left to draw, so
// it is dropped the same way, and a look that was one of the themes made of
// them is a look with no theme.
[[nodiscard]] bool wasRetiredType(const QString& type) {
    static const QStringList retired = {
        QStringLiteral("circle"),    QStringLiteral("ring"),   QStringLiteral("rectangle"),
        QStringLiteral("path"),      QStringLiteral("image"),  QStringLiteral("strings"),
        QStringLiteral("record"),    QStringLiteral("lights"), QStringLiteral("bloom"),
        QStringLiteral("particles"),
    };

    return retired.contains(type);
}

[[nodiscard]] bool wasRetiredShader(const QString& shader) {
    static const QStringList retired = {
        QStringLiteral("builtin:equalizer"), QStringLiteral("builtin:flow"),
        QStringLiteral("builtin:galaxy"),    QStringLiteral("builtin:spiral"),
        QStringLiteral("builtin:glass_bars"), QStringLiteral("builtin:deep_sea"),
        QStringLiteral("builtin:retro_tv"),  QStringLiteral("builtin:ridge"),
        QStringLiteral("builtin:sand"),      QStringLiteral("builtin:synthwave"),
        QStringLiteral("builtin:pulse"),
    };

    return retired.contains(shader);
}

[[nodiscard]] bool wasRetiredTheme(const QString& name) {
    static const QStringList retired = {
        QStringLiteral("Circular Equalizer"), QStringLiteral("Milkdrop Flow"),
        QStringLiteral("Galaxy"),             QStringLiteral("Spiral Galaxy"),
        QStringLiteral("Glass Bars"),         QStringLiteral("Three lines"),
        QStringLiteral("Synthwave Horizon"),  QStringLiteral("Ridgelines"),
        QStringLiteral("Retro TV"),           QStringLiteral("Deep Sea"),
        QStringLiteral("Cymatic Sand"),       QStringLiteral("Vinyl"),
    };

    return retired.contains(name);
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
        // Only the two every scene has. A scene that started with one of
        // everything would be a scene nobody asked for.
        if (!schema.inEveryScene) {
            continue;
        }

        StyleLayer layer;
        layer.id = schema.type;
        layer.type = schema.type;
        document.m_layers.append(layer);
    }

    return document;
}

QString StyleDocument::addElement(const QString& type) {
    const LayerSchema* schema = styleSchema().layer(type);
    if (schema == nullptr) {
        return {};
    }

    // The ones every scene has are already in it, and there is only ever
    // one of each.
    if (schema->inEveryScene && hasLayer(type)) {
        return {};
    }

    QString id = type;
    for (int number = 2; hasLayer(id); ++number) {
        id = QStringLiteral("%1-%2").arg(type).arg(number);
    }

    StyleLayer layer;
    layer.id = id;
    layer.type = type;

    // On top of what is already there, which is where somebody adding
    // something expects to find it.
    m_layers.append(layer);
    return id;
}

bool StyleDocument::removeElement(const QString& layerId) {
    const StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr) {
        return false;
    }

    const LayerSchema* schema = styleSchema().layer(layer->type);
    if (schema != nullptr && !schema->removable) {
        return false;
    }

    const qsizetype removed =
        m_layers.removeIf([&layerId](const StyleLayer& each) { return each.id == layerId; });
    return removed > 0;
}

bool StyleDocument::moveElement(const QString& layerId, int toIndex) {
    const qsizetype from = indexOfLayer(layerId);
    if (from < 0) {
        return false;
    }

    const qsizetype to = std::clamp<qsizetype>(toIndex, 0, m_layers.size() - 1);
    if (to == from) {
        return false;
    }

    m_layers.move(from, to);
    return true;
}

QString StyleDocument::elementName(const QString& layerId) const {
    const StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr) {
        return {};
    }

    if (!layer->name.isEmpty()) {
        return layer->name;
    }

    const LayerSchema* schema = styleSchema().layer(layer->type);
    return schema == nullptr ? layer->type : schema->label;
}

bool StyleDocument::setElementName(const QString& layerId, const QString& name) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr || layer->name == name) {
        return false;
    }

    layer->name = name;
    return true;
}

bool StyleDocument::hasAnyReaction() const {
    return std::any_of(m_layers.cbegin(), m_layers.cend(), [](const StyleLayer& layer) {
        return !layer.reactions.isEmpty();
    });
}

bool StyleDocument::followsTheMusic() const {
    if (hasAnyReaction()) {
        return true;
    }

    // The kinds that listen on their own rather than through a binding.
    const QStringList listeners = {QString::fromUtf8(kSpectrumType),
                                   QString::fromUtf8(kSpectrumDeviceType),
                                   QString::fromUtf8(kInkType),
                                   QString::fromUtf8(kPixelHeartType),
                                   QString::fromUtf8(kShadertoyType)};

    if (std::any_of(m_layers.cbegin(), m_layers.cend(), [&listeners](const StyleLayer& layer) {
            return layer.enabled && listeners.contains(layer.type);
        })) {
        return true;
    }

    // And the cards that move with the sound: level meters, a spectrum, a
    // glow that leans with the bass.
    const QStringList metered = {QStringLiteral("capsule"),
                                 QStringLiteral("float"),
                                 QStringLiteral("psych"),
                                 QStringLiteral("sheet"),
                                 QStringLiteral("tape"),
                                 QStringLiteral("player"),
                                 QStringLiteral("cyber"),
                                 QStringLiteral("terminal"),
                                 QStringLiteral("aura"),
                                 QStringLiteral("gradient")};
    const QString lyrics = QString::fromUtf8(kLyricsLayerId);
    return std::any_of(m_layers.cbegin(), m_layers.cend(), [&](const StyleLayer& layer) {
        return layer.enabled && layer.id == lyrics
               && metered.contains(value(layer.id, QStringLiteral("cardStyle")).toString());
    });
}

bool StyleDocument::movesOnItsOwn() const {
    const QStringList movers = {QString::fromUtf8(kShadertoyType), QString::fromUtf8(kFishType)};
    return std::any_of(m_layers.cbegin(), m_layers.cend(), [&movers](const StyleLayer& layer) {
        return layer.enabled && movers.contains(layer.type);
    });
}

QList<Reaction> StyleDocument::reactions(const QString& layerId) const {
    const StyleLayer* layer = findLayer(layerId);
    return layer == nullptr ? QList<Reaction>{} : layer->reactions;
}

bool StyleDocument::setReactions(const QString& layerId, const QList<Reaction>& reactions) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr || layer->reactions == reactions) {
        return false;
    }

    layer->reactions = reactions;
    return true;
}

bool StyleDocument::addReaction(const QString& layerId, const Reaction& reaction) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr) {
        return false;
    }

    layer->reactions.append(reaction);
    return true;
}

bool StyleDocument::removeReaction(const QString& layerId, int index) {
    StyleLayer* layer = findLayer(layerId);
    if (layer == nullptr || index < 0 || index >= layer->reactions.size()) {
        return false;
    }

    layer->reactions.removeAt(index);
    return true;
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

qsizetype StyleDocument::indexOfLayer(const QString& layerId) const {
    for (qsizetype index = 0; index < m_layers.size(); ++index) {
        if (m_layers.at(index).id == layerId) {
            return index;
        }
    }

    return -1;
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

bool StyleDocument::replaceLayer(const StyleLayer& layer) {
    StyleLayer* mine = findLayer(layer.id);
    if (mine == nullptr || mine->type != layer.type) {
        return false;
    }

    *mine = layer;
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

        if (!layer.name.isEmpty()) {
            object.insert(kNameOfLayerKey, layer.name);
        }

        if (!layer.reactions.isEmpty()) {
            QJsonArray reactions;
            for (const Reaction& reaction : layer.reactions) {
                reactions.append(reactionToJson(reaction));
            }
            object.insert(kReactionsKey, reactions);
        }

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

        if (wasRetiredType(type) ||
            (type == QString::fromUtf8(kShadertoyType) &&
             wasRetiredShader(source.value(kPropertiesKey)
                                  .toObject()
                                  .value(QStringLiteral("shader"))
                                  .toString()))) {
            if (wasRetiredTheme(document.m_name)) {
                document.m_name = fallback.m_name;
            }
            continue;
        }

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

        layer.name = source.value(kNameOfLayerKey).toString();

        const QJsonArray reactions = source.value(kReactionsKey).toArray();
        for (const QJsonValue& value : reactions) {
            if (!value.isObject()) {
                note(problems, QStringLiteral("a reaction that is not an object was dropped"));
                continue;
            }

            const Reaction reaction = reactionFromJson(value.toObject(), problems);

            // A reaction naming a property this build has never heard of is
            // kept, the same way the property itself would be: the document
            // may have been written by a later version, and throwing it away
            // would quietly lose the user's work.
            layer.reactions.append(reaction);
        }

        document.m_layers.append(layer);
    }

    // A file may mention one of the two every scene has and say nothing
    // about the other, in the same way that it may mention one property.
    // Those arrive at their defaults rather than missing; the kinds that
    // are only there when somebody added one do not.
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
