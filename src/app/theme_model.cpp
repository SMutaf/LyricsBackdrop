#include "app/theme_model.h"

#include "core/i_rhythm_source.h"
#include "style/property_schema.h"
#include "style/style_document.h"
#include "style/style_model.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonDocument>
#include <QFileInfo>
#include <QLoggingCategory>

#include <algorithm>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logThemes, "lw.app.themes")

// The two headings the cards fall under. Written here rather than in the
// QML because the list has to be grouped by something the model offers.
const QString kPresets = QStringLiteral("Presets");
const QString kYours = QStringLiteral("Your themes");

// The layers a theme is made of: everything but the words. The words are
// chosen apart, under the lyric styles and the cards, so a theme picked or
// shown neither brings its own words nor takes the user's away.
[[nodiscard]] bool isScene(const style::StyleLayer& layer) {
    return layer.type != QString::fromUtf8(style::kLyricsLayerId)
           && layer.type != QStringLiteral("background");
}

[[nodiscard]] bool hasScene(const style::StyleDocument& document) {
    for (const style::StyleLayer& layer : document.layers()) {
        if (isScene(layer)) {
            return true;
        }
    }
    return false;
}

// A theme as it would be on the screen: its own scene, with the words the
// user has now.
[[nodiscard]] style::StyleDocument withWordsOf(style::StyleDocument theme,
                                               const style::StyleDocument& current) {
    for (const style::StyleLayer& layer : current.layers()) {
        if (!isScene(layer)) {
            theme.replaceLayer(layer);
        }
    }
    return theme;
}

// A name for what a card shows, the same every run for the same look: the
// picture kept of it on disk is found again by it.
[[nodiscard]] QString previewKeyOf(const style::StyleDocument& document) {
    // With what the card is drawn over, so that a picture taken over
    // something else -- the wallpaper, which cards once had -- is taken again.
    const QByteArray written = QByteArrayLiteral("no wallpaper|") +
                               QJsonDocument(document.toJson()).toJson(QJsonDocument::Compact);
    return QString::fromLatin1(
        QCryptographicHash::hash(written, QCryptographicHash::Sha1).toHex().left(24));
}

// A file dialog hands over a URL; a file dialog on a desktop hands over a
// local one.
[[nodiscard]] QString pathOf(const QUrl& file) {
    return file.isLocalFile() ? file.toLocalFile() : file.toString();
}

}  // namespace

ThemeModel::ThemeModel(ThemeLibrary& library, QObject* parent)
    : QAbstractListModel(parent), m_library(library) {}

int ThemeModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_themes.size());
}

QVariant ThemeModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_themes.size()) {
        return {};
    }

    const ThemeLibrary::Theme& theme = m_themes.at(index.row());

    switch (role) {
    case NameRole:
        return theme.name;
    case SectionRole:
        return theme.yours ? kYours : kPresets;
    case YoursRole:
        return theme.yours;
    case IsCurrentRole:
        return index.row() == m_currentRow;
    case LookRole:
        return QVariant::fromValue(static_cast<QObject*>(m_looks.at(index.row())));
    case PreviewKeyRole:
        return previewKeyOf(m_looks.at(index.row())->document());
    case ShippedPictureRole: {
        if (theme.yours) {
            return QString();
        }
        const QString file = QStringLiteral(":/lw/app/previews/themes/%1.jpg").arg(theme.fileName);
        return QFile::exists(file) ? QStringLiteral("qrc") + file : QString();
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> ThemeModel::roleNames() const {
    return {
        {NameRole, QByteArrayLiteral("name")},
        {SectionRole, QByteArrayLiteral("section")},
        {YoursRole, QByteArrayLiteral("yours")},
        {IsCurrentRole, QByteArrayLiteral("isCurrent")},
        {LookRole, QByteArrayLiteral("look")},
        {PreviewKeyRole, QByteArrayLiteral("previewKey")},
        {ShippedPictureRole, QByteArrayLiteral("shippedPicture")},
    };
}

QStringList ThemeModel::demoThemes() {
    // Themes not ready to be offered: still drawn for anyone using one, but
    // left out of the gallery until they have been thought over again.
    return {QStringLiteral("synthwave_horizon"), QStringLiteral("ridgelines"),
            QStringLiteral("retro_tv"), QStringLiteral("deep_sea"),
            QStringLiteral("cymatic_sand"), QStringLiteral("vinyl")};
}

QStringList ThemeModel::themeOrder() {
    return {QStringLiteral("silk"), QStringLiteral("orb"),
            QStringLiteral("spectrum"), QStringLiteral("particle_field"),
            QStringLiteral("cover_lens"), QStringLiteral("sound_sea"),
            QStringLiteral("block_heart"), QStringLiteral("filaments"),
            QStringLiteral("spectrum_device"), QStringLiteral("pixel_heart")};
}

void ThemeModel::refresh() {
    beginResetModel();

    // Only themes with something that moves to the music: a theme of words
    // alone would be no different from no theme now that the words are
    // chosen apart. The user's own are kept whatever is in them.
    m_themes.clear();
    m_plain = style::StyleDocument::defaults();

    QList<ThemeLibrary::Theme> all = m_library.themes();
    const QStringList order = themeOrder();
    const auto placeOf = [&order](const ThemeLibrary::Theme& theme) {
        const qsizetype at = order.indexOf(theme.fileName);
        return theme.yours ? order.size() + 1 : at < 0 ? order.size() : at;
    };
    std::stable_sort(all.begin(), all.end(), [&placeOf](const auto& left, const auto& right) {
        return placeOf(left) < placeOf(right);
    });

    const QStringList demos = demoThemes();

    for (const ThemeLibrary::Theme& theme : all) {
        if (!theme.yours && theme.fileName == QStringLiteral("default")) {
            m_plain = theme.document;
        }
        if (!theme.yours && demos.contains(theme.fileName)) {
            continue;
        }
        if (theme.yours || hasScene(theme.document)) {
            m_themes.append(theme);
        }
    }

    // Enough style objects for the rows, made once and kept. They are
    // children of this model, so nothing here owns a pointer it has to
    // remember to free.
    while (m_looks.size() < m_themes.size()) {
        auto* look = new style::StyleModel(this);
        // Resting until a card draws it live: a card shows a picture of it
        // the rest of the time, and nothing has to step for a picture.
        look->setResting(true);
        look->setRhythmSource(m_rhythm);
        m_looks.append(look);
    }
    // What a card shows: the scene alone, the words off, since the words
    // are not what choosing it changes.
    for (int row = 0; row < m_themes.size(); ++row) {
        style::StyleDocument shown = m_themes.at(row).document;
        shown.setLayerEnabled(QString::fromUtf8(style::kLyricsLayerId), false);
        m_looks.at(row)->setDocument(shown);
    }

    m_currentRow = -1;
    endResetModel();

    markCurrent();
}

void ThemeModel::setRhythmSource(core::IRhythmSource* source) {
    if (m_rhythm == source) {
        return;
    }

    m_rhythm = source;

    for (style::StyleModel* look : m_looks) {
        look->setRhythmSource(source);
    }
}

void ThemeModel::setCurrentDocument(const style::StyleDocument& document) {
    if (m_current == document) {
        return;
    }

    m_current = document;

    markCurrent();
    emit currentChanged();
}

void ThemeModel::markCurrent() {
    int found = -1;
    for (int row = 0; row < m_themes.size(); ++row) {
        if (withWordsOf(m_themes.at(row).document, m_current) == m_current) {
            found = row;
            break;
        }
    }

    // Changed since, it is still that theme.
    for (int row = 0; found < 0 && row < m_themes.size(); ++row) {
        const style::StyleDocument& theme = m_themes.at(row).document;
        if (theme.name() == m_current.name() && theme.layerIds() == m_current.layerIds()) {
            found = row;
        }
    }

    if (found == m_currentRow) {
        return;
    }

    const int was = m_currentRow;
    m_currentRow = found;

    // Two rows at most change, and a card that is not one of them must not
    // be built again: it is drawing an animation.
    if (was >= 0 && was < m_themes.size()) {
        emit dataChanged(index(was, 0), index(was, 0), {IsCurrentRole});
    }
    if (found >= 0) {
        emit dataChanged(index(found, 0), index(found, 0), {IsCurrentRole});
    }
}

void ThemeModel::choose(int row) {
    if (row < 0 || row >= m_themes.size()) {
        return;
    }

    // Nothing to say: the preview is already showing what happened.
    setMessage({});

    emit chosen(withWordsOf(m_themes.at(row).document, m_current));
}

void ThemeModel::chooseNone() {
    setMessage({});
    emit chosen(withWordsOf(m_plain, m_current));
}

void ThemeModel::restoreCurrent() {
    if (currentEdited()) {
        setMessage({});
        emit taken(withWordsOf(m_themes.at(m_currentRow).document, m_current));
    }
}

bool ThemeModel::currentEdited() const {
    return m_currentRow >= 0 && m_currentRow < m_themes.size()
           && withWordsOf(m_themes.at(m_currentRow).document, m_current) != m_current;
}

void ThemeModel::saveCurrentAs(const QString& name) {
    ThemeLibrary::Theme saved;
    QString error;

    if (!m_library.save(name, m_current, &saved, &error)) {
        setMessage(error);
        return;
    }

    refresh();

    // The look is that theme now, name and all, which is what marks the new
    // card as the one in use.
    setMessage(tr("Saved as “%1”.").arg(saved.name));
    emit taken(saved.document);
}

void ThemeModel::importFile(const QUrl& file) {
    const QString path = pathOf(file);

    ThemeLibrary::Theme opened;
    QString error;
    if (!m_library.read(path, &opened, &error)) {
        setMessage(error);
        return;
    }

    // Kept as well as used, so that a theme brought in once is a card from
    // then on rather than a file to go and find again.
    ThemeLibrary::Theme saved;
    QString keepError;
    if (!m_library.save(opened.name, opened.document, &saved, &keepError)) {
        qCWarning(logThemes) << "could not keep" << path << ":" << keepError;

        setMessage(tr("Using “%1”, but it could not be kept: %2").arg(opened.name, keepError));
        emit taken(opened.document);
        return;
    }

    refresh();

    setMessage(tr("“%1” is in your themes.").arg(saved.name));
    emit taken(saved.document);
}

void ThemeModel::exportCurrentTo(const QUrl& file) {
    QString error;

    const QString written = m_library.exportTo(pathOf(file), m_current, &error);
    if (written.isEmpty()) {
        setMessage(error);
        return;
    }

    setMessage(tr("Written to %1.").arg(QFileInfo(written).fileName()));
}

QString ThemeModel::message() const {
    return m_message;
}

void ThemeModel::setMessage(const QString& message) {
    if (m_message == message) {
        return;
    }

    m_message = message;
    emit messageChanged();
}

QString ThemeModel::suggestedName() const {
    return m_current.name();
}

}  // namespace lw::app
