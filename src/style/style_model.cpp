#include "style/style_model.h"

#include "style/property_schema.h"
#include "style/style_migration.h"

namespace lw::style {

StyleModel::StyleModel(QObject* parent) : QObject(parent), m_document(StyleDocument::defaults()) {}

const StyleDocument& StyleModel::document() const {
    return m_document;
}

void StyleModel::setDocument(const StyleDocument& document) {
    if (m_document == document) {
        return;
    }

    m_document = document;
    emit changed();
}

void StyleModel::setFromJson(const QJsonObject& object) {
    // An empty object is what a view sees before the application has said
    // anything, and the defaults are the right thing to draw then.
    if (object.isEmpty()) {
        resetToDefaults();
        return;
    }

    setDocument(readStyleOrLegacy(object));
}

void StyleModel::resetToDefaults() {
    setDocument(StyleDocument::defaults());
}

QString StyleModel::name() const {
    return m_document.name();
}

QVariantMap StyleModel::layers() const {
    QVariantMap all;

    for (const StyleLayer& layer : m_document.layers()) {
        QVariantMap values = m_document.resolved(layer.id);

        // Alongside the properties, so that QML can ask whether a layer is
        // on without a second lookup.
        values.insert(QStringLiteral("enabled"), layer.enabled);
        values.insert(QStringLiteral("type"), layer.type);

        all.insert(layer.id, values);
    }

    return all;
}

QVariantMap StyleModel::lyrics() const {
    return layers().value(QString::fromUtf8(kLyricsLayerId)).toMap();
}

QVariantMap StyleModel::background() const {
    return layers().value(QString::fromUtf8(kBackgroundLayerId)).toMap();
}

QVariant StyleModel::value(const QString& layerId, const QString& key) const {
    return m_document.value(layerId, key);
}

}  // namespace lw::style
