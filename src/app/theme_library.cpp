#include "app/theme_library.h"

#include "view/theme_loader.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QStringList>

#include <utility>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logThemes, "lw.app.themes")

const QString kSuffix = QStringLiteral(".json");

// Long enough for any name worth typing, short enough that the file name is
// still a file name on every system this runs on.
constexpr int kMaxFileNameLength = 64;

// What a file calls itself, which is not the same question as what the
// document it holds is called: a document is read on top of the defaults,
// so one that says nothing comes back wearing the default name. Asked of
// the file, every theme that does not name itself is named after its file
// instead of all being called the same thing.
[[nodiscard]] QString nameIn(const QJsonObject& object) {
    return object.value(QStringLiteral("name")).toString().trimmed();
}

}  // namespace

ThemeLibrary::ThemeLibrary(view::ThemeLoader& loader, QString writableDirectory)
    : m_loader(loader), m_writableDirectory(std::move(writableDirectory)) {}

QString ThemeLibrary::writableDirectory() const {
    return m_writableDirectory;
}

QList<ThemeLibrary::Theme> ThemeLibrary::themes() const {
    QList<Theme> presets;
    QList<Theme> yours;

    const QString mine =
        m_writableDirectory.isEmpty() ? QString{} : QDir(m_writableDirectory).absolutePath();

    for (const view::ThemeLoader::ThemeFile& file : m_loader.themeFiles()) {
        const QJsonObject object = view::ThemeLoader::loadFromFile(file.path);
        if (object.isEmpty()) {
            // Unreadable, and the loader has already said so. One bad file
            // is not a reason to offer the user nothing.
            continue;
        }

        QStringList problems;

        const QString declared = nameIn(object);

        Theme theme;
        theme.document = style::StyleDocument::fromJson(object, &problems);
        theme.fileName = file.name;
        theme.name = declared.isEmpty() ? file.name : declared;
        theme.yours = !mine.isEmpty() && QFileInfo(file.path).absolutePath() == mine;

        // So that the card, the caption and the document all say the same
        // thing about what this theme is called.
        theme.document.setName(theme.name);

        for (const QString& problem : problems) {
            qCInfo(logThemes) << "theme" << file.name << ":" << problem;
        }

        if (theme.yours) {
            yours.append(theme);
        } else {
            presets.append(theme);
        }
    }

    return presets + yours;
}

QString ThemeLibrary::fileNameFor(const QString& name) {
    QString cleaned;

    // Whatever the name is made of, the file is made of letters, digits and
    // dashes. Letters outside this alphabet are letters too, and keeping
    // them is the difference between a name somebody recognises and a row
    // of dashes.
    for (const QChar character : name.trimmed().toLower()) {
        if (character.isLetterOrNumber()) {
            cleaned.append(character);
        } else if (!cleaned.isEmpty() && !cleaned.endsWith(QLatin1Char('-'))) {
            cleaned.append(QLatin1Char('-'));
        }
    }

    cleaned = cleaned.left(kMaxFileNameLength);
    while (cleaned.endsWith(QLatin1Char('-'))) {
        cleaned.chop(1);
    }

    return cleaned;
}

bool ThemeLibrary::write(const QString& filePath,
                         const style::StyleDocument& document,
                         QString* error) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        qCWarning(logThemes) << "could not write" << filePath << file.errorString();
        if (error != nullptr) {
            *error = file.errorString();
        }
        return false;
    }

    // Indented, because a theme file is something people read, edit by hand
    // and send to each other.
    const QJsonDocument asData(document.toJson());
    if (file.write(asData.toJson(QJsonDocument::Indented)) < 0 || !file.flush()) {
        qCWarning(logThemes) << "could not write" << filePath << file.errorString();
        if (error != nullptr) {
            *error = file.errorString();
        }
        return false;
    }

    return true;
}

bool ThemeLibrary::save(const QString& name,
                        const style::StyleDocument& document,
                        Theme* saved,
                        QString* error) {
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("Give the theme a name first.");
        }
        return false;
    }

    const QString fileName = fileNameFor(trimmed);
    if (fileName.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("There is nothing in that name a file can be called.");
        }
        return false;
    }

    if (m_writableDirectory.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("There is nowhere on this machine to keep a theme.");
        }
        return false;
    }

    if (!QDir().mkpath(m_writableDirectory)) {
        if (error != nullptr) {
            *error = QStringLiteral("Could not make the themes directory.");
        }
        return false;
    }

    // The name the user typed is the name the document carries from now on,
    // so that what the editor says the look is called and what the card says
    // are the same thing.
    style::StyleDocument named = document;
    named.setName(trimmed);

    const QString path = QDir(m_writableDirectory).filePath(fileName + kSuffix);
    if (!write(path, named, error)) {
        return false;
    }

    qCInfo(logThemes) << "saved" << path;

    if (saved != nullptr) {
        *saved = Theme{trimmed, fileName, true, named};
    }

    return true;
}

bool ThemeLibrary::read(const QString& filePath, Theme* theme, QString* error) const {
    const QJsonObject object = view::ThemeLoader::loadFromFile(filePath);
    if (object.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("That file is not a theme.");
        }
        return false;
    }

    // A file from a newer version is read as far as it goes, like every
    // other file this application reads, and says what it could not use.
    QStringList problems;
    const style::StyleDocument document = style::StyleDocument::fromJson(object, &problems);
    for (const QString& problem : problems) {
        qCInfo(logThemes) << "theme file" << filePath << ":" << problem;
    }

    if (theme != nullptr) {
        const QString fileName = QFileInfo(filePath).completeBaseName();
        const QString declared = nameIn(object);

        theme->document = document;
        theme->fileName = fileName;
        theme->name = declared.isEmpty() ? fileName : declared;
        theme->yours = false;
        theme->document.setName(theme->name);
    }

    return true;
}

QString ThemeLibrary::exportTo(const QString& filePath,
                               const style::StyleDocument& document,
                               QString* error) const {
    if (filePath.isEmpty()) {
        if (error != nullptr) {
            *error = QStringLiteral("Say where the file should go.");
        }
        return {};
    }

    QString path = filePath;
    if (!path.endsWith(kSuffix, Qt::CaseInsensitive)) {
        path += kSuffix;
    }

    if (!write(path, document, error)) {
        return {};
    }

    qCInfo(logThemes) << "exported to" << path;
    return path;
}

}  // namespace lw::app
