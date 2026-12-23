#pragma once

#include "app/theme_library.h"
#include "style/style_document.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QUrl>
#include <QVariant>

namespace lw::core {
class IRhythmSource;
}

namespace lw::style {
class StyleModel;
}

namespace lw::app {

// The themes, as the editor's cards.
//
// Each row carries a style object of its own, because a card is not a
// picture of a theme: it is the real view drawing that theme's document over
// the same placeholder song as the big preview. What a card shows is
// therefore exactly what picking it does.
//
// Picking one is reported rather than performed. This model has no idea
// there is an undo history, and the editor has no idea there are files;
// whoever composed them connected the two.
class ThemeModel : public QAbstractListModel {
    Q_OBJECT

    // What became of the last thing the user asked for, in words for the
    // panel. Empty until they ask for something.
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)

    // What to put in the name box: what the look is called already, so that
    // saving over a theme is a click rather than a word-perfect retype.
    // Whether the look is one of these themes with something about it
    // changed, which is when there is anything to put back.
    Q_PROPERTY(bool currentEdited READ currentEdited NOTIFY currentChanged)

    Q_PROPERTY(QString suggestedName READ suggestedName NOTIFY currentChanged)

public:
    // The built-in themes the gallery leaves out for now, by file name.
    [[nodiscard]] static QStringList demoThemes();

    // The order the others are shown in, by file name: the ones that catch
    // the eye and the kinds people look for first. One not named here comes
    // after them, and the user's own after all of these.
    [[nodiscard]] static QStringList themeOrder();

    enum Role {
        NameRole = Qt::UserRole + 1,

        // Which heading the card sits under, so the list groups itself.
        SectionRole,

        YoursRole,

        // True while this is the theme in use, changed or not.
        IsCurrentRole,

        // The document as the view reads one, for the thumbnail to draw.
        LookRole,
        // A name for what the card shows, the same every run for the same
        // look, for the picture of it kept on disk.
        PreviewKeyRole,

        // The picture the application ships for it, made ahead of time by
        // tools/make_gallery_pictures.ps1, or nothing when there is none.
        ShippedPictureRole,
    };

    explicit ThemeModel(ThemeLibrary& library, QObject* parent = nullptr);

    // Whose beat the cards follow. A card is the real view, so a theme that
    // moves with the music only moves on a card if there is music; the
    // editor hands over the invented beat its preview already runs on. The
    // source must outlive this model.
    void setRhythmSource(core::IRhythmSource* source);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // The look being edited, which decides which card is marked as the one
    // in use and what the name box offers.
    void setCurrentDocument(const style::StyleDocument& document);

    // Reads the themes again. Cheap enough to do whenever the editor opens,
    // which is what makes a theme file copied in by hand turn up.
    Q_INVOKABLE void refresh();

    Q_INVOKABLE void choose(int row);

    // No theme: the words, or their card, alone on the wallpaper. Not a card
    // of its own, since it would be an empty picture.
    Q_INVOKABLE void chooseNone();

    // The theme in use as it comes, with the words left alone.
    Q_INVOKABLE void restoreCurrent();
    Q_INVOKABLE void saveCurrentAs(const QString& name);

    // Both are given what a file dialog hands over, which is a URL.
    Q_INVOKABLE void importFile(const QUrl& file);
    Q_INVOKABLE void exportCurrentTo(const QUrl& file);

    [[nodiscard]] QString message() const;
    [[nodiscard]] QString suggestedName() const;
    [[nodiscard]] bool currentEdited() const;

signals:
    // This is the look now. The editor takes it as one step, so a preset
    // tried and disliked is one undo away.
    void chosen(const lw::style::StyleDocument& document);

    // This is the look now, exactly: a theme just saved or opened, or put
    // back to how it comes. Nothing kept of it from before counts.
    void taken(const lw::style::StyleDocument& document);

    void messageChanged();
    void currentChanged();

private:
    void setMessage(const QString& message);
    void markCurrent();

    ThemeLibrary& m_library;

    QList<ThemeLibrary::Theme> m_themes;

    // The plain look, for having no theme.
    style::StyleDocument m_plain = style::StyleDocument::defaults();

    // One per row, kept and handed a new document rather than made again:
    // a card holds on to the one it was given, and a row that outlives its
    // object would be a card drawing from nothing.
    QList<style::StyleModel*> m_looks;

    // Not owned: whoever composed the editor owns the beat.
    core::IRhythmSource* m_rhythm = nullptr;

    style::StyleDocument m_current = style::StyleDocument::defaults();
    QString m_message;
    int m_currentRow = -1;
};

}  // namespace lw::app
