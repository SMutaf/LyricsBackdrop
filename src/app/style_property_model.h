#pragma once

#include "style/style_document.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QVariant>

namespace lw::app {

// The controls for one category of the style editor, as a list the QML binds
// to.
//
// Every row comes from the property schema: its type, its range, its label.
// The editor builds a control from the type and the range and nothing else,
// so a property added to the schema appears in this list, and therefore in
// the editor, without a line of interface code being written for it.
//
// It is a list model rather than a plain list so that a value changing
// updates the row in place. A list that was replaced whole would take the
// control the user is dragging with it.
// Whether a layer is one of those being looked at. "words" is the words, the
// card they may be in and the ground behind them; "scene" is everything a
// theme puts on the wallpaper; nothing at all is every layer.
[[nodiscard]] bool layerInScope(const QString& layerId, const QString& scope);

class StylePropertyModel : public QAbstractListModel {
    Q_OBJECT

    // What a closed section says about itself: how many of its settings
    // have been changed, and their names, so a section can be left shut
    // without hiding what is in it.
    Q_PROPERTY(int changedCount READ changedCount NOTIFY summaryChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY summaryChanged)

public:
    enum Role {
        // Where the value lives, which is what a control sends back.
        LayerIdRole = Qt::UserRole + 1,
        LayerLabelRole,
        KeyRole,

        // What kind of control to build, as one of "bool", "int", "real",
        // "color", "enum" or "text".
        TypeRole,

        // A particular control the schema asked for instead, or empty for
        // whatever the type calls for.
        ControlRole,

        LabelRole,
        UnitRole,
        OptionsRole,

        MinimumRole,
        MaximumRole,
        StepRole,

        ValueRole,

        // False once the user has changed it, which is when offering to put
        // it back is worth anything.
        IsDefaultRole,
        // True for the first row under a heading of its own, which is where
        // that heading is drawn.
        StartsHeadingRole,
    };

    explicit StylePropertyModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // Rebuilds the list for a category. Every property of every layer that
    // belongs to that group, in the order the layers are drawn and the schema
    // declares them.
    // Only the layers the scope covers: see layerInScope.
    void rebuild(const style::StyleDocument& document, const QString& group, const QString& scope = {});

    // Takes the values again without touching the rows, so a control keeps
    // whatever the user is doing to it.
    void refresh(const style::StyleDocument& document);

    [[nodiscard]] int changedCount() const;
    [[nodiscard]] QString summary() const;

signals:
    void summaryChanged();

private:
    struct Row {
        QString layerId;
        QString layerLabel;
        QString key;
        QString type;
        QString control;
        QString label;
        QString unit;
        QStringList options;
        qreal minimum = 0.0;
        qreal maximum = 0.0;
        qreal step = 0.0;
        QVariant value;
        bool isDefault = true;
        bool startsHeading = false;
    };

    [[nodiscard]] QStringList keysFor(const style::StyleDocument& document) const;

    QList<Row> m_rows;

    // Which category the rows were built for, so that an edit which changes
    // what belongs in it can build them again.
    QString m_group;
    QString m_scope;
};

}  // namespace lw::app
