#include "app/theme_library.h"

#include "view/theme_loader.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QStringList>

#include <utility>

namespace lw::app {
namespace {

Q_LOGGING_CATEGORY(logThemes, "lw.app.themes")

// What a file calls itself, which is not the same question as what the
// document it holds is called: a document is read on top of the defaults,
// so one that says nothing comes back wearing the default name. Asked of
// the file, every theme that does not name itself is named after its file
// instead of all being called the same thing.
[[nodiscard]] QString nameIn(const QJsonObject& object) {
    return object.value(QStringLiteral("name")).toString().trimmed();
}

}  // namespace

ThemeLibrary::ThemeLibrary(view::ThemeLoader& loader, QString userDirectory)
    : m_loader(loader), m_userDirectory(std::move(userDirectory)) {}

QList<ThemeLibrary::Theme> ThemeLibrary::themes() const {
    QList<Theme> presets;
    QList<Theme> yours;

    const QString mine =
        m_userDirectory.isEmpty() ? QString{} : QDir(m_userDirectory).absolutePath();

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

}  // namespace lw::app
