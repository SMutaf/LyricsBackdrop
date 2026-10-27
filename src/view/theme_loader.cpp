#include "view/theme_loader.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLoggingCategory>
#include <QStandardPaths>

#include <algorithm>

namespace lw::view {
namespace {

Q_LOGGING_CATEGORY(logThemes, "lw.view.themes")

const QString kSuffix = QStringLiteral(".json");

}  // namespace

QString ThemeLoader::userDirectory() {
    const QString configDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (configDirectory.isEmpty()) {
        return {};
    }

    return QDir(configDirectory).filePath(QStringLiteral("themes"));
}

ThemeLoader::ThemeLoader() {
    QStringList paths;

    // A theme the user wrote wins over the installed one of the same name.
    const QString mine = userDirectory();
    if (!mine.isEmpty()) {
        paths.append(mine);
    }

    // Next to the application, which covers both an installed copy and a
    // build directory that has the themes beside the binary.
    const QString applicationDirectory = QCoreApplication::applicationDirPath();
    if (!applicationDirectory.isEmpty()) {
        paths.append(QDir(applicationDirectory).filePath(QStringLiteral("themes")));
        paths.append(QDir(applicationDirectory)
                         .filePath(QStringLiteral("../share/lyrics-wallpaper/themes")));
    }

    m_searchPaths = paths;
}

void ThemeLoader::setSearchPaths(const QStringList& directories) {
    m_searchPaths = directories;
}

QStringList ThemeLoader::searchPaths() const {
    return m_searchPaths;
}

QStringList ThemeLoader::availableThemes() const {
    QStringList names;

    for (const ThemeFile& file : themeFiles()) {
        names.append(file.name);
    }

    return names;
}

QList<ThemeLoader::ThemeFile> ThemeLoader::themeFiles() const {
    QList<ThemeFile> found;

    QStringList directories = m_searchPaths;
    directories.append(QString::fromUtf8(kBuiltInDirectory));

    for (const QString& directory : directories) {
        const QFileInfoList files =
            QDir(directory).entryInfoList({QStringLiteral("*") + kSuffix}, QDir::Files, QDir::Name);
        for (const QFileInfo& file : files) {
            const QString name = file.completeBaseName();

            // The first one found is the one that would be loaded, so it is
            // also the one listed: whoever reads this list and then asks for
            // that name gets the file named here.
            const bool already =
                std::any_of(found.cbegin(), found.cend(), [&name](const ThemeFile& each) {
                    return each.name.compare(name, Qt::CaseInsensitive) == 0;
                });
            if (!already) {
                found.append({name, file.absoluteFilePath()});
            }
        }
    }

    return found;
}

QString ThemeLoader::findFile(const QString& name) const {
    if (name.isEmpty()) {
        return {};
    }

    QStringList directories = m_searchPaths;
    directories.append(QString::fromUtf8(kBuiltInDirectory));

    for (const QString& directory : directories) {
        const QString candidate = QDir(directory).filePath(name + kSuffix);
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }

    return {};
}

QJsonObject ThemeLoader::loadByName(const QString& name) const {
    const QString path = findFile(name);
    if (path.isEmpty()) {
        qCWarning(logThemes) << "no theme called" << name;
        return {};
    }

    return loadFromFile(path);
}

QJsonObject ThemeLoader::loadFromFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qCWarning(logThemes) << "could not read" << path << file.errorString();
        return {};
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (document.isNull() || !document.isObject()) {
        // A broken theme file leaves the view on its defaults rather than
        // blank, and says why.
        qCWarning(logThemes) << "could not parse" << path << error.errorString();
        return {};
    }

    return document.object();
}

}  // namespace lw::view
