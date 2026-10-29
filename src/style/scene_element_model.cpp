#include "style/scene_element_model.h"

#include <QString>

namespace lw::style {
namespace {

const QString kIdKey = QStringLiteral("id");

}  // namespace

SceneElementModel::SceneElementModel(QObject* parent) : QAbstractListModel(parent) {}

int SceneElementModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_elements.size());
}

QVariant SceneElementModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_elements.size()) {
        return {};
    }

    return role == ElementRole ? m_elements.at(index.row()) : QVariant{};
}

QHash<int, QByteArray> SceneElementModel::roleNames() const {
    return {{ElementRole, QByteArrayLiteral("element")}};
}

bool SceneElementModel::sameShapeAs(const QVariantList& elements) const {
    if (elements.size() != m_elements.size()) {
        return false;
    }

    for (int row = 0; row < elements.size(); ++row) {
        if (elements.at(row).toMap().value(kIdKey) != m_elements.at(row).toMap().value(kIdKey)) {
            return false;
        }
    }

    return true;
}

void SceneElementModel::setElements(const QVariantList& elements) {
    if (sameShapeAs(elements)) {
        // The same scene with different numbers in it, which is what every
        // frame of a moving scene is.
        m_elements = elements;

        if (!m_elements.isEmpty()) {
            emit dataChanged(
                index(0), index(static_cast<int>(m_elements.size()) - 1), {ElementRole});
        }

        return;
    }

    beginResetModel();
    m_elements = elements;
    endResetModel();
}

}  // namespace lw::style
