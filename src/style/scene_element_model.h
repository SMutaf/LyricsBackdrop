#pragma once

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

namespace lw::style {

// The scene's elements as a list a view can keep.
//
// The scene is handed over sixty times a second while anything in it moves.
// As a plain list that is a new list every frame, and a view given a new list
// throws away everything it had built and builds it again: every shape, every
// picture, every record, sixty times a second. Most of them are the same
// elements they were a frame ago with one number changed.
//
// So the elements are a model instead. The rows are the elements, and a frame
// that changed nothing but their values says exactly that, which leaves the
// view holding what it already built.
class SceneElementModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        // The whole element as a map: everything the schema declares for it,
        // resolved, plus whatever the music or the clock has done to it.
        ElementRole = Qt::UserRole + 1,
    };

    explicit SceneElementModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // The scene as it is now. The same elements in the same order is a
    // change of values; anything else is a different scene.
    void setElements(const QVariantList& elements);

private:
    [[nodiscard]] bool sameShapeAs(const QVariantList& elements) const;

    QVariantList m_elements;
};

}  // namespace lw::style
