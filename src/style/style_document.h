#pragma once

#include "style/reaction.h"

#include <QJsonObject>
#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

namespace lw::style {

// One layer of the scene.
//
// It holds only what differs from the schema's defaults. A document is
// therefore as small as the number of things the user actually changed, and a
// property added in a later version arrives at its default rather than
// missing: there is nothing in a saved file to say otherwise.
struct StyleLayer {
    // Unique within the document, and what the view asks for a layer by.
    QString id;

    // Which set of properties this layer has, from the schema.
    QString type;

    bool enabled = true;

    // What to call it in the editor's list. Empty means the type's own
    // name, which is what an element nobody renamed is called.
    QString name;

    // Only the properties that differ from the default.
    QVariantMap values;

    // What this element's properties follow in the music. Kept with the
    // element rather than in a list of their own: a reaction belongs to the
    // thing it moves, and deleting that thing takes its reactions with it.
    QList<Reaction> reactions;

    bool operator==(const StyleLayer& other) const = default;
};

// The whole look, as data.
//
// A value type on purpose: the editor's undo history is a stack of these, and
// a theme file is one of these written out. Nothing in here draws, reads a
// file or knows the editor exists.
class StyleDocument {
public:
    // Raised when the meaning of something already saved changes, never for
    // adding a property: a property the file does not mention falls back to
    // its default on its own.
    static constexpr int kSchemaVersion = 1;

    StyleDocument() = default;

    // A scene with the two elements every scene has, each at its defaults:
    // the backdrop and the words. The rest are added.
    [[nodiscard]] static StyleDocument defaults();

    // Adds one of whatever the schema declares, on top of the rest, and
    // says what it ended up being called. Empty for a type the schema does
    // not know, or one there may only be one of.
    QString addElement(const QString& type);

    // False for an element that is not there, or the one that cannot be
    // taken away.
    bool removeElement(const QString& layerId);

    // Moves an element up or down the order it is drawn in. False when it
    // is already where it was asked to go.
    bool moveElement(const QString& layerId, int toIndex);

    [[nodiscard]] QString elementName(const QString& layerId) const;
    bool setElementName(const QString& layerId, const QString& name);

    // True when anything in this scene has a reaction on it.
    [[nodiscard]] bool hasAnyReaction() const;

    // True when anything in this scene follows the music at all, whether
    // through a reaction or by being the kind of element that listens on
    // its own, as a set of strings does.
    //
    // This is what decides whether this machine listens: a scene that
    // follows nothing needs no audio device opened for it. Asked in one
    // place so that the thing that opens the device and the thing that
    // draws the scene can never disagree about it.
    [[nodiscard]] bool followsTheMusic() const;

    // True when anything in this scene moves with the playing rather than
    // with the sound: a record turns while a song is playing whether or not
    // anybody is listening to the speakers.
    [[nodiscard]] bool movesWithPlayback() const;

    // True when anything in this scene moves whatever the music is doing:
    // a shader goes on flowing and a ring of smoke goes on breathing when
    // the song is paused or there is none. A scene that froze there looked
    // broken rather than quiet.
    [[nodiscard]] bool movesOnItsOwn() const;

    [[nodiscard]] QList<Reaction> reactions(const QString& layerId) const;
    bool setReactions(const QString& layerId, const QList<Reaction>& reactions);
    bool addReaction(const QString& layerId, const Reaction& reaction);
    bool removeReaction(const QString& layerId, int index);

    [[nodiscard]] QString name() const;
    void setName(const QString& name);

    [[nodiscard]] const QList<StyleLayer>& layers() const;
    [[nodiscard]] bool hasLayer(const QString& layerId) const;
    [[nodiscard]] QStringList layerIds() const;

    // Every property of a layer with the defaults filled in, which is what
    // the view draws from. Empty for a layer that is not there.
    [[nodiscard]] QVariantMap resolved(const QString& layerId) const;

    // One property, defaulted if the document does not mention it. An invalid
    // QVariant means there is no such property on that layer at all.
    [[nodiscard]] QVariant value(const QString& layerId, const QString& key) const;

    // False when nothing changed: no such layer or property, a value that
    // cannot be read as that property's type, or a value already in place.
    //
    // A value equal to the default is stored as nothing at all rather than
    // as itself, so that a document never grows by being set back to how it
    // started.
    bool setValue(const QString& layerId, const QString& key, const QVariant& value);

    bool resetValue(const QString& layerId, const QString& key);
    bool resetLayer(const QString& layerId);

    [[nodiscard]] bool isDefault(const QString& layerId, const QString& key) const;

    [[nodiscard]] bool isLayerEnabled(const QString& layerId) const;
    bool setLayerEnabled(const QString& layerId, bool enabled);

    // Puts this layer, whole -- its values, reactions, name and whether it
    // is on -- in place of the layer with the same id. False when there is
    // no layer with that id, or it is a layer of another kind.
    bool replaceLayer(const StyleLayer& layer);

    [[nodiscard]] QJsonObject toJson() const;

    // Reads a document on top of the defaults, so a file may mention one
    // property and inherit the rest.
    //
    // Anything the schema does not recognise is dropped and, when `problems`
    // is given, said out loud: an unknown layer type, an unknown property, a
    // value of the wrong type, a number outside its range. A document is
    // always usable afterwards, which is what keeps a hand-edited file from
    // leaving a blank desktop.
    [[nodiscard]] static StyleDocument fromJson(const QJsonObject& object,
                                                QStringList* problems = nullptr);

    bool operator==(const StyleDocument& other) const = default;

private:
    [[nodiscard]] StyleLayer* findLayer(const QString& layerId);
    [[nodiscard]] const StyleLayer* findLayer(const QString& layerId) const;
    [[nodiscard]] qsizetype indexOfLayer(const QString& layerId) const;

    QString m_name;
    QList<StyleLayer> m_layers;
};

// The schema version a saved document was written at, or zero when it does
// not say. Read before the document itself, by whoever has to decide whether
// writing over the file would throw something away.
[[nodiscard]] int schemaVersionOf(const QJsonObject& object);

}  // namespace lw::style

// Carried by signals, which is how an edit reaches the desktop.
Q_DECLARE_METATYPE(lw::style::StyleDocument)
