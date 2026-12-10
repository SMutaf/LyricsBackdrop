#include "app/lyric_style_model.h"

#include "core/i_rhythm_source.h"
#include "style/property_schema.h"
#include "style/style_model.h"

namespace lw::app {
namespace {

const QString kLyricStyleKey = QStringLiteral("lyricStyle");

// The ids the schema offers, which is the only place that knows them.
[[nodiscard]] QStringList idsFromSchema(const QString& key) {
    const style::LayerSchema* layer =
        style::styleSchema().layer(QString::fromUtf8(style::kLyricsLayerId));
    if (layer == nullptr) {
        return {};
    }

    const style::PropertySpec* spec = layer->property(key);
    return spec == nullptr ? QStringList{} : spec->options;
}

}  // namespace

LyricStyleModel::LyricStyleModel(QObject* parent) : LyricStyleModel(kLyricStyleKey, parent) {}

LyricStyleModel::LyricStyleModel(const QString& key, QObject* parent)
    : QAbstractListModel(parent), m_key(key), m_ids(idsFromSchema(key)),
      m_current(style::StyleDocument::defaults()) {
    for (int row = 0; row < m_ids.size(); ++row) {
        // Children of this model, so nothing here owns a pointer it has to
        // remember to free.
        m_looks.append(new style::StyleModel(this));
    }

    refreshLooks();
}

void LyricStyleModel::setRhythmSource(core::IRhythmSource* source) {
    if (m_rhythm == source) {
        return;
    }

    m_rhythm = source;

    for (style::StyleModel* look : m_looks) {
        look->setRhythmSource(source);
    }
}

int LyricStyleModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_ids.size());
}

QVariant LyricStyleModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_ids.size()) {
        return {};
    }

    const QString id = m_ids.at(index.row());

    switch (role) {
    case IdRole:
        return id;
    case NameRole:
        return m_key == kLyricStyleKey ? style::lyricStyleLabel(id) : style::cardStyleLabel(id);
    case IsCurrentRole:
        return m_current.value(QString::fromUtf8(style::kLyricsLayerId), m_key).toString() == id;
    case LookRole:
        return QVariant::fromValue(m_looks.at(index.row()));
    case YoursRole:
        return false;
    default:
        return {};
    }
}

QHash<int, QByteArray> LyricStyleModel::roleNames() const {
    return {
        {IdRole, QByteArrayLiteral("styleId")},
        {NameRole, QByteArrayLiteral("name")},
        {IsCurrentRole, QByteArrayLiteral("isCurrent")},
        {LookRole, QByteArrayLiteral("look")},
        {YoursRole, QByteArrayLiteral("yours")},
    };
}

void LyricStyleModel::setCurrentDocument(const style::StyleDocument& document) {
    if (m_current == document) {
        return;
    }

    m_current = document;
    refreshLooks();

    if (!m_ids.isEmpty()) {
        emit dataChanged(index(0), index(static_cast<int>(m_ids.size()) - 1));
    }
}

void LyricStyleModel::refreshLooks() {
    const QString lyrics = QString::fromUtf8(style::kLyricsLayerId);

    for (int row = 0; row < m_ids.size() && row < m_looks.size(); ++row) {
        style::StyleDocument shown = m_current;
        shown.setValue(lyrics, m_key, m_ids.at(row));

        // Only the words: the theme's scene is chosen apart and is not what
        // this card is showing. And a lyric style is shown as words on the
        // wallpaper, not inside whatever card is chosen.
        for (const style::StyleLayer& layer : m_current.layers()) {
            if (layer.type != lyrics && layer.type != QStringLiteral("background")) {
                shown.setLayerEnabled(layer.id, false);
            }
        }
        if (m_key != QStringLiteral("cardStyle")) {
            shown.setValue(lyrics, QStringLiteral("cardStyle"), QStringLiteral("none"));
        }

        m_looks.at(row)->setDocument(shown);
        m_looks.at(row)->setRhythmSource(m_rhythm);
    }
}

QString LyricStyleModel::idAt(int row) const {
    return row >= 0 && row < m_ids.size() ? m_ids.at(row) : QString{};
}

}  // namespace lw::app
