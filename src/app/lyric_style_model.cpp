#include "app/lyric_style_model.h"

#include "core/i_rhythm_source.h"
#include "style/property_schema.h"
#include "style/style_model.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace lw::app {
namespace {

// A name for what a card shows, the same every run for the same look: the
// picture kept of it on disk is found again by it.
[[nodiscard]] QString previewKeyOf(const style::StyleDocument& document, bool showsBehind) {
    // With what the card is drawn over, so that a picture taken over
    // something else -- the wallpaper, which cards once had -- is taken again.
    //
    // Only what the card draws: the layers switched off here -- the theme's
    // scene -- keep their settings in the document, and with them in the
    // name every change to the theme made every card a new picture to take
    // again, which is why the gallery kept coming up black. The document's
    // own name is left out for the same reason.
    QJsonObject json = document.toJson();
    QJsonArray shown;
    for (const QJsonValue& layer : json.value(QStringLiteral("layers")).toArray()) {
        if (layer.toObject().value(QStringLiteral("enabled")).toBool(true)) {
            shown.append(layer);
        }
    }
    json.insert(QStringLiteral("layers"), shown);
    json.remove(QStringLiteral("name"));
    const QByteArray written = (showsBehind ? QByteArrayLiteral("treble clef, settled|")
                                            : QByteArrayLiteral("no wallpaper, settled|")) +
                               QJsonDocument(json).toJson(QJsonDocument::Compact);
    return QString::fromLatin1(
        QCryptographicHash::hash(written, QCryptographicHash::Sha1).toHex().left(24));
}

const QString kLyricStyleKey = QStringLiteral("lyricStyle");

// The styles whose letters show what is behind them.
[[nodiscard]] bool showsBehind(const QString& id) {
    return id == QStringLiteral("cutout") || id == QStringLiteral("inverted");
}

// The ids the schema offers, which is the only place that knows them.
[[nodiscard]] QStringList idsFromSchema(const QString& key) {
    const style::LayerSchema* layer =
        style::styleSchema().layer(QString::fromUtf8(style::kLyricsLayerId));
    if (layer == nullptr) {
        return {};
    }

    const style::PropertySpec* spec = layer->property(key);
    if (spec == nullptr) {
        return {};
    }

    // Having none at all is left out, which would be an empty picture: the
    // window has a button for that.
    QStringList ids = spec->options;
    ids.removeAll(QStringLiteral("none"));
    return ids;
}

}  // namespace

LyricStyleModel::LyricStyleModel(QObject* parent) : LyricStyleModel(kLyricStyleKey, parent) {}

LyricStyleModel::LyricStyleModel(const QString& key, QObject* parent)
    : QAbstractListModel(parent), m_key(key), m_ids(idsFromSchema(key)),
      m_current(style::StyleDocument::defaults()) {
    for (int row = 0; row < m_ids.size(); ++row) {
        // Children of this model, so nothing here owns a pointer it has to
        // remember to free.
        // Resting until a card draws it live: a card shows a picture of it
        // the rest of the time, and nothing has to step for a picture.
        auto* look = new style::StyleModel(this);
        look->setResting(true);
        m_looks.append(look);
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
    case PreviewKeyRole:
        return previewKeyOf(m_looks.at(index.row())->document(), showsBehind(id));
    case ShippedPictureRole: {
        // Only the cards have pictures made ahead of time. A lyric style is
        // the user's own words in their own look, and is drawn here.
        const QString file = QStringLiteral(":/lw/app/previews/%1/%2.jpg").arg(m_key, id);
        return QFile::exists(file) ? QStringLiteral("qrc") + file : QString();
    }
    case YoursRole:
        return false;
    case ShowsBehindRole:
        return showsBehind(id);
    case FollowsWordsRole:
        // Not one that has been told to go by the line.
        return m_key == kLyricStyleKey && style::lyricStyleFollowsWords(id) &&
               m_looks.at(index.row())
                   ->document()
                   .value(QString::fromUtf8(style::kLyricsLayerId), QStringLiteral("wordByWord"))
                   .toBool();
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
        {PreviewKeyRole, QByteArrayLiteral("previewKey")},
        {ShippedPictureRole, QByteArrayLiteral("shippedPicture")},
        {YoursRole, QByteArrayLiteral("yours")},
        {ShowsBehindRole, QByteArrayLiteral("showsBehind")},
        {FollowsWordsRole, QByteArrayLiteral("followsWords")},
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

void LyricStyleModel::setChooser(
    std::function<style::StyleDocument(const QString&, const QString&)> chooser) {
    m_chooser = std::move(chooser);
    refreshLooks();
}

void LyricStyleModel::refreshLooks() {
    const QString lyrics = QString::fromUtf8(style::kLyricsLayerId);

    for (int row = 0; row < m_ids.size() && row < m_looks.size(); ++row) {
        style::StyleDocument shown = m_chooser ? m_chooser(m_key, m_ids.at(row)) : m_current;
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
        } else if (shown.resolved(lyrics).value(QStringLiteral("lyricStyle")).toString() ==
                   QStringLiteral("none")) {
            // What is chosen for the words on the wallpaper says nothing of
            // a card: with none of them its picture is still the same one.
            shown.setValue(lyrics, QStringLiteral("lyricStyle"), QStringLiteral("list"));
        }

        // Where the words sit is the user's own, not the look's: a card
        // shows them where they sit by default. With them, moving the words
        // on the preview made every card a new picture, and the whole
        // gallery was taken again with each step of the drag.
        for (const char* place : {"anchor", "offsetX", "offsetY", "marginPx"}) {
            shown.resetValue(lyrics, QString::fromLatin1(place));
        }

        m_looks.at(row)->setDocument(shown);
        m_looks.at(row)->setRhythmSource(m_rhythm);
    }
}

QString LyricStyleModel::idAt(int row) const {
    return row >= 0 && row < m_ids.size() ? m_ids.at(row) : QString{};
}

}  // namespace lw::app
