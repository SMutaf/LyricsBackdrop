#include "view/theme_loader.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLoggingCategory>
#include <QStandardPaths>

namespace lw::view {
namespace {

Q_LOGGING_CATEGORY(logThemes, "lw.view.themes")

const QString kSuffix = QStringLiteral(".json");

// Where the compiled-in themes live. They are the last resort, and the reason
// a build straight out of the build directory still draws something.
const QString kBuiltInDirectory = QStringLiteral(":/lw/themes");

}  // namespace

ThemeLoader::ThemeLoader() {
    QStringList paths;

    // A theme the user wrote wins over the installed one of the same name.
    const QString configDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (!configDirectory.isEmpty()) {
        paths.append(QDir(configDirectory).filePath(QStringLiteral("themes")));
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

    QStringList directories = m_searchPaths;
    directories.append(kBuiltInDirectory);

    for (const QString& directory : directories) {
        const QFileInfoList files =
            QDir(directory).entryInfoList({QStringLiteral("*") + kSuffix}, QDir::Files, QDir::Name);
        for (const QFileInfo& file : files) {
            const QString name = file.completeBaseName();
            if (!names.contains(name, Qt::CaseInsensitive)) {
                names.append(name);
            }
        }
    }

    return names;
}

QString ThemeLoader::findFile(const QString& name) const {
    if (name.isEmpty()) {
        return {};
    }

    QStringList directories = m_searchPaths;
    directories.append(kBuiltInDirectory);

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
