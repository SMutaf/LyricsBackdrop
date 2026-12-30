#pragma once

#include "app/style_property_model.h"
#include "style/style_document.h"
#include "style/style_model.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantList>

class QAbstractItemModel;

namespace lw::app {

// The style editor, without any of its interface.
//
// It holds the document being edited, the history behind it and the list of
// controls for whichever category is open. The window draws what is here and
// calls back into it; nothing about how the editor looks is decided in this
// file, and nothing about what a style contains is decided in the window.
//
// Every edit is shown at once, on the preview and on the real desktop, which
// is why there are two signals rather than one: a slider being dragged asks
// for the look to be shown, and only when the drag ends does the step land in
// the history and become the look to keep. Without that, a drag across a
// slider would leave a hundred steps to undo and a hundred writes to disk.
class StyleEditor : public QObject {
    Q_OBJECT

    // The document being edited, for the preview to render.
    Q_PROPERTY(lw::style::StyleModel* style READ style CONSTANT)

    // The categories down the side, as [{id, label}]. Only the ones this
    // look has something in: a scene with no shapes in it has nothing to
    // say about shapes.
    Q_PROPERTY(QVariantList categories READ categories NOTIFY documentChanged)
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY categoryChanged)

    // What is being looked at: "words", "scene", or everything when empty.
    // A colour of the words and a colour of the theme are in the same
    // category, and only the ones of the thing in hand are shown.
    Q_PROPERTY(QString scope READ scope WRITE setScope NOTIFY shownChanged)

    // The categories that have something of that thing in them.
    Q_PROPERTY(QVariantList shownCategories READ shownCategories NOTIFY shownChanged)

    // The controls for the open category, built from the schema.
    Q_PROPERTY(QAbstractItemModel* properties READ properties CONSTANT)

    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)

    // True while nothing has been changed from the compiled-in defaults, on
    // the look or on anything kept for later,
    // which is when there is nothing for a reset to do.
    Q_PROPERTY(bool isDefault READ isDefault NOTIFY documentChanged)

    // True while the words, or the card they are in, are as they come, with
    // nothing about them changed.
    Q_PROPERTY(bool wordsAreDefault READ wordsAreDefault NOTIFY documentChanged)

    Q_PROPERTY(QString styleName READ styleName NOTIFY documentChanged)

    // What has been chosen, for the panel to offer settings only for a
    // thing that is there: a scene from a theme, a card, a way of laying
    // out the words.
    Q_PROPERTY(bool hasScene READ hasScene NOTIFY documentChanged)
    Q_PROPERTY(bool hasCard READ hasCard NOTIFY documentChanged)
    Q_PROPERTY(bool hasLyricStyle READ hasLyricStyle NOTIFY documentChanged)

public:
    // Far more steps than anybody undoes, and still nothing next to what a
    // document costs: a document holds only what differs from the defaults.
    static constexpr int kMaxHistory = 200;

    // What there is before anything has been chosen, and what a reset of
    // everything goes back to: the words alone, in the style that shows best
    // what this does, just as the gallery would give it.
    [[nodiscard]] static style::StyleDocument firstLook();

    explicit StyleEditor(QObject* parent = nullptr);

    // What the application is using now. Starts the history again: this is a
    // new editing session, not a step within one.
    void setDocument(const style::StyleDocument& document);
    [[nodiscard]] const style::StyleDocument& document() const;

    [[nodiscard]] style::StyleModel* style();
    [[nodiscard]] QVariantList categories() const;
    [[nodiscard]] QString scope() const;
    void setScope(const QString& scope);
    [[nodiscard]] QVariantList shownCategories() const;
    [[nodiscard]] bool hasScene() const;
    [[nodiscard]] bool hasCard() const;
    [[nodiscard]] bool hasLyricStyle() const;
    [[nodiscard]] QString category() const;
    void setCategory(const QString& category);
    [[nodiscard]] QAbstractItemModel* properties();

    // The controls for any one category, for a panel that shows several at
    // once. Made the first time it is asked for and kept, and kept up to
    // date like the one above.
    Q_INVOKABLE lw::app::StylePropertyModel* propertiesFor(const QString& group);

    [[nodiscard]] bool canUndo() const;
    [[nodiscard]] bool canRedo() const;
    [[nodiscard]] bool isDefault() const;
    [[nodiscard]] bool wordsAreDefault() const;
    [[nodiscard]] QString styleName() const;

    // Every way of showing the words, every card and every theme keeps its
    // own settings. The ones not in use are kept here, by what they are of;
    // the one in use is in the document. A thing never chosen before is not
    // here, and comes as it is.
    [[nodiscard]] const QHash<QString, style::StyleDocument>& kept() const;
    void setKept(const QHash<QString, style::StyleDocument>& kept);

    // The look as it would be with that lyric style or card chosen, its own
    // settings with it. `key` is "lyricStyle" or "cardStyle".
    [[nodiscard]] style::StyleDocument documentWith(const QString& key, const QString& id) const;

    // Called from the QML as the controls are used.
    Q_INVOKABLE void setValue(const QString& layerId, const QString& key, const QVariant& value);
    // Where the theme's scene is among the words and their card: "back",
    // "middle" or "front". Everything in it together, as one step.
    Q_INVOKABLE void setSceneStacking(const QString& stacking);
    Q_INVOKABLE void resetValue(const QString& layerId, const QString& key);
    // The whole look, and whatever was kept for every other style, card and
    // theme.
    Q_INVOKABLE void resetAll();

    // The lyric style or card in use back to how it comes, every setting of
    // it, as one step.
    Q_INVOKABLE void resetWords();

    // Every setting in one category back to its default, as one step: the
    // ones shown, so a theme's colours stay when the words' are reset.
    Q_INVOKABLE void resetGroup(const QString& group);

    // A whole look at once, which is what choosing a theme is. One step in
    // the history like any other, so a preset tried and disliked is one
    // undo away rather than a document to rebuild by hand.
    //
    // A theme changed before comes back as it was left, and the one in use
    // already stays as it is.
    void applyTheme(const style::StyleDocument& document);

    // The same, exactly as given: a theme just saved or opened from a file,
    // or put back to how it comes.
    void takeTheme(const style::StyleDocument& document);

    // Everything between these two is one step to undo. A control that
    // changes in one go, such as a switch, needs neither.
    Q_INVOKABLE void beginGesture();
    Q_INVOKABLE void endGesture();

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

signals:
    void categoryChanged();
    void historyChanged();
    void documentChanged();
    void shownChanged();

    // Show this, without keeping it. What a slider being dragged produces.
    void previewRequested(const lw::style::StyleDocument& document);

    // This is the look now: keep it.
    void committed(const lw::style::StyleDocument& document);

private:
    void apply();
    void push();

    [[nodiscard]] bool hasAnythingIn(const QString& group, const QString& scope = {}) const;
    [[nodiscard]] QVariantList categoriesIn(const QString& scope) const;
    void keepCategoryReachable();

    style::StyleDocument m_document = style::StyleDocument::defaults();
    style::StyleModel m_style;
    StylePropertyModel m_properties;
    QHash<QString, StylePropertyModel*> m_groupModels;

    void rebuildGroupModels();
    void keepWords();
    bool putBack(const QString& layerId, const QString& key);
    void useTheme(const style::StyleDocument& document);

    QHash<QString, style::StyleDocument> m_kept;

    QString m_category;
    QString m_scope;

    // The history is a list of documents, with m_position pointing at the one
    // in use. Undo walks back along it and a new edit cuts off whatever was
    // ahead.
    QList<style::StyleDocument> m_history;
    int m_position = 0;

    int m_gestureDepth = 0;
};

}  // namespace lw::app
