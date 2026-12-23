#pragma once

#include "style/style_document.h"

#include <QList>
#include <QString>

namespace lw::view {
class ThemeLoader;
}

namespace lw::app {

// The themes on this machine: the presets that ship with the application,
// and whatever the user has put in a directory of their own.
//
// Files are all this does. What a theme contains is the document's business
// and what the editor does with one is the editor's.
class ThemeLibrary {
public:
    // One saved style document.
    struct Theme {
        // What a card is called: the name inside the document, or the file's
        // own name when the document does not say.
        QString name;

        // What the file is called, without the .json.
        QString fileName;

        // The user's own rather than shipped with the application.
        bool yours = false;

        style::StyleDocument document;
    };

    // Everything found anywhere but `userDirectory` is a preset: compiled
    // in, or installed beside the application. An empty directory means the
    // user has none.
    ThemeLibrary(view::ThemeLoader& loader, QString userDirectory);

    // Read from disk every time, so a file dropped into the directory while
    // the application is running is there the next time the editor asks.
    // Presets first, then the user's own.
    [[nodiscard]] QList<Theme> themes() const;

private:
    view::ThemeLoader& m_loader;
    QString m_userDirectory;
};

}  // namespace lw::app
