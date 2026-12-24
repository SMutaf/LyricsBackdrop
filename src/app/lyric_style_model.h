#pragma once

#include "style/style_document.h"

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QVariant>

#include <functional>

namespace lw::core {
class IRhythmSource;
}

namespace lw::style {
class StyleModel;
}

namespace lw::app {

// The ways the words can be shown, as cards.
//
// A card is not a picture of a style: it is the real view drawing the look
// being edited in that style, over the same placeholder song as the big
// preview. What a card shows is therefore exactly what choosing it does, and
// a style that moves with the singing moves on its card.
//
// Which styles there are comes from the schema, so a style added there has a
// card without anything here being touched.
//
// The same model shows the cards the words can sit in, which are chosen the
// same way: it is told which of the words' choices it lists.
class LyricStyleModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Role {
        // The id the document holds, and what to call it on the card.
        IdRole = Qt::UserRole + 1,
        NameRole,

        // True while this is the style the look being edited uses.
        IsCurrentRole,

        // The look, in this style, as the view reads one.
        LookRole,

        // Always false. The cards are the same cards the themes use, and a
        // style is nobody's own.
        YoursRole,
        // A name for what the card shows, the same every run for the same
        // look, for the picture of it kept on disk.
        PreviewKeyRole,

        // True for a style whose letters show what is behind them, which has
        // to be drawn over something to be seen.
        ShowsBehindRole,

        // True for a style that shows each word as it is sung, for a song
        // that says when that is.
        FollowsWordsRole,

        // The picture the application ships for it, made ahead of time by
        // tools/make_gallery_pictures.ps1, or nothing when there is none.
        ShippedPictureRole,
    };

    explicit LyricStyleModel(QObject* parent = nullptr);

    // Listing another of the words' choices: "cardStyle" for the cards.
    explicit LyricStyleModel(const QString& key, QObject* parent = nullptr);

    // Whose beat the cards follow, for a look that moves with the music.
    // The source must outlive this model.
    void setRhythmSource(core::IRhythmSource* source);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // The look being edited. Every card draws it, each in its own style, so
    // the cards show the user's own words rather than a sample of somebody
    // else's taste.
    void setCurrentDocument(const style::StyleDocument& document);

    // What the look would be with that choice made, its own settings with it,
    // so that a card shows what choosing it does. Without one, every card is
    // the look being edited with only that choice changed.
    void setChooser(std::function<style::StyleDocument(const QString& key, const QString& id)> chooser);

    // The id of the style in that row, for whoever is applying the choice.
    [[nodiscard]] Q_INVOKABLE QString idAt(int row) const;

private:
    void refreshLooks();

    std::function<style::StyleDocument(const QString&, const QString&)> m_chooser;
    QString m_key;
    QStringList m_ids;
    QList<style::StyleModel*> m_looks;

    style::StyleDocument m_current;
    core::IRhythmSource* m_rhythm = nullptr;
};

}  // namespace lw::app
