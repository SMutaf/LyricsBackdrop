#include "app/theme_model.h"

#include "core/i_rhythm_source.h"
#include "style/style_model.h"

#include <QFileInfo>
#include <QLoggingCategory>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logThemes, "lw.app.themes")

// The two headings the cards fall under. Written here rather than in the
// QML because the list has to be grouped by something the model offers.
const QString kPresets = QStringLiteral("Presets");
const QString kYours = QStringLiteral("Your themes");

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
    };
}

void ThemeModel::refresh() {
    beginResetModel();

    m_themes = m_library.themes();

    // Enough style objects for the rows, made once and kept. They are
    // children of this model, so nothing here owns a pointer it has to
    // remember to free.
    while (m_looks.size() < m_themes.size()) {
        auto* look = new style::StyleModel(this);
        look->setRhythmSource(m_rhythm);
        m_looks.append(look);
    }
    for (int row = 0; row < m_themes.size(); ++row) {
        m_looks.at(row)->setDocument(m_themes.at(row).document);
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

    emit currentChanged();
    markCurrent();
}

void ThemeModel::markCurrent() {
    int found = -1;
    for (int row = 0; row < m_themes.size(); ++row) {
        if (m_themes.at(row).document == m_current) {
            found = row;
            break;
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

    emit chosen(m_themes.at(row).document);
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
    emit chosen(saved.document);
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
        emit chosen(opened.document);
        return;
    }

    refresh();

    setMessage(tr("“%1” is in your themes.").arg(saved.name));
    emit chosen(saved.document);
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
