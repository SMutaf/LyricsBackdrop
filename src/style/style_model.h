#pragma once

#include "style/style_document.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVariantMap>

namespace lw::style {

// A style document as QML reads it.
//
// Every layer is offered as a map of resolved values rather than as a
// property per setting. That is what makes the architecture requirement hold:
// a new property appears in the map the moment it is in the schema, so
// neither this class nor the QML that reads it has to be touched to draw
// with it or to offer a control for it.
//
// One signal for the whole document: a style changes all at once or not at
// all, and the view relays out once rather than once per setting.
class StyleModel : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString name READ name NOTIFY changed)

    // Layer id to the layer's resolved values. Everything the document holds,
    // including layers this build's view does not know how to draw.
    Q_PROPERTY(QVariantMap layers READ layers NOTIFY changed)

    // The two the view draws, offered by name because the view necessarily
    // knows what words and what background are.
    Q_PROPERTY(QVariantMap lyrics READ lyrics NOTIFY changed)
    Q_PROPERTY(QVariantMap background READ background NOTIFY changed)

public:
    explicit StyleModel(QObject* parent = nullptr);

    [[nodiscard]] const StyleDocument& document() const;
    void setDocument(const StyleDocument& document);

    // Reads a document that arrived as data, which is how it reaches a view
    // running in another process.
    void setFromJson(const QJsonObject& object);

    void resetToDefaults();

    [[nodiscard]] QString name() const;
    [[nodiscard]] QVariantMap layers() const;
    [[nodiscard]] QVariantMap lyrics() const;
    [[nodiscard]] QVariantMap background() const;

    // One value, for a caller that wants a single property rather than a
    // layer. QML has the maps; this is for C++ and for tests.
    [[nodiscard]] Q_INVOKABLE QVariant value(const QString& layerId, const QString& key) const;

signals:
    void changed();

private:
    StyleDocument m_document;
};

}  // namespace lw::style
