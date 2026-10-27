#pragma once

#include "style/style_document.h"

#include <QList>
#include <QString>

namespace lw::view {
class ThemeLoader;
}

namespace lw::app {

// The themes on this machine: the presets that ship with the application,
// and whatever the user has saved.
//
// Files are all this does. What a theme contains is the document's business
// and what the editor does with one is the editor's; this reads them, writes
// them, and says what went wrong in words somebody can act on.
class ThemeLibrary {
public:
    // One saved style document.
    struct Theme {
        // What a card is called: the name inside the document, or the file's
        // own name when the document does not say.
        QString name;

        // What the file is called, without the .json.
        QString fileName;

        // Saved by the user rather than shipped with the application, and
        // therefore the only kind that can be written over.
        bool yours = false;

        style::StyleDocument document;
    };

    // Everything found anywhere but `writableDirectory` is a preset:
    // compiled in, or installed beside the application. An empty directory
    // means there is nowhere on this machine to save one.
    ThemeLibrary(view::ThemeLoader& loader, QString writableDirectory);

    [[nodiscard]] QString writableDirectory() const;

    // Read from disk every time, so a file dropped into the directory while
    // the application is running is there the next time the editor asks.
    // Presets first, then the user's own.
    [[nodiscard]] QList<Theme> themes() const;

    // Writes a document as a theme of that name, over a theme of the same
    // name the user saved before. Both out parameters may be null.
    bool save(const QString& name,
              const style::StyleDocument& document,
              Theme* saved,
              QString* error);

    // Reads a theme file from wherever it happens to be, which is how one
    // arrives from somebody else.
    bool read(const QString& filePath, Theme* theme, QString* error) const;

    // Writes a document wherever the user said, adding the suffix if they
    // did not. The file written, or empty when it could not be.
    [[nodiscard]] QString exportTo(const QString& filePath,
                                   const style::StyleDocument& document,
                                   QString* error) const;

    // What a theme of that name is saved as, or empty when nothing usable
    // survives: a name is what the user typed, and a file name is not.
    [[nodiscard]] static QString fileNameFor(const QString& name);

private:
    bool write(const QString& filePath, const style::StyleDocument& document, QString* error) const;

    view::ThemeLoader& m_loader;
    QString m_writableDirectory;
};

}  // namespace lw::app
