#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

namespace lw::view {

// Finds theme files.
//
// Themes are looked for in order: the user's own configuration directory
// first, so a theme they wrote wins; then wherever the application was
// installed; and finally the one compiled in, which is why the view always
// has a theme even from a build directory with nothing installed.
//
// Adding a theme is adding a file to any of those places. Nothing here lists
// the themes it knows about.
class ThemeLoader {
public:
    // The name every search falls back to.
    static constexpr const char* kDefaultThemeName = "default";

    // Where the themes compiled into the application live. Looked at last,
    // and the one place that is always there.
    static constexpr const char* kBuiltInDirectory = ":/lw/themes";

    // One theme file, as it was found.
    struct ThemeFile {
        // What the file is called, without the .json.
        QString name;
        QString path;
    };

    // Where a theme the user saves belongs: the themes directory inside
    // their configuration directory, which is also the first place looked.
    // Empty when the platform offers nowhere to write.
    [[nodiscard]] static QString userDirectory();

    ThemeLoader();

    // Directories are searched in the order given, before the compiled-in
    // themes. Replaces the default search path.
    void setSearchPaths(const QStringList& directories);
    [[nodiscard]] QStringList searchPaths() const;

    // Theme names, without the .json, in the order they would be found, with
    // a name appearing in two places listed once.
    [[nodiscard]] QStringList availableThemes() const;

    // Every theme file, in the order they would be found, with a name that
    // turns up in two places listed once: the one that wins.
    [[nodiscard]] QList<ThemeFile> themeFiles() const;

    // Reads a theme by name, or an empty object when there is no such theme.
    [[nodiscard]] QJsonObject loadByName(const QString& name) const;

    // Reads a theme from an explicit file, which is how the debug tools try
    // one out without installing it.
    [[nodiscard]] static QJsonObject loadFromFile(const QString& path);

private:
    [[nodiscard]] QString findFile(const QString& name) const;

    QStringList m_searchPaths;
};

}  // namespace lw::view
