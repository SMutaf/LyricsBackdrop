#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include <utility>

namespace lw::style {

// What a style document may contain, declared once.
//
// Every property says what type it is, what it may range over, what it
// defaults to and what to call it. That is enough for three different things
// to be derived from this one table rather than written three times: the
// defaults a document falls back to, the validation a document is read
// through, and the controls the editor shows.
//
// Adding a property is adding an entry here. Nothing else has to know about
// it: the editor builds a control from the type and the range, and a document
// that predates the property simply falls back to its default.

enum class PropertyType {
    Bool,
    Int,
    Real,
    Color,
    Enum,
    Text,
};

// The categories the editor groups controls into. Ids rather than labels
// because the id is what a property refers to and what a saved document
// records; the label is only ever shown.
struct GroupSpec {
    QString id;
    QString label;
};

struct PropertySpec {
    QString key;
    PropertyType type = PropertyType::Real;

    // What the editor shows beside the control, and which group it goes in.
    QString label;
    QString group;

    QVariant defaultValue;

    // Int and Real only, and inclusive at both ends. `step` is what one
    // notch of a slider or spin box moves by.
    qreal minimum = 0.0;
    qreal maximum = 0.0;
    qreal step = 0.0;

    // Enum only: the values the property may take, in the order to show them.
    QStringList options;

    // "px", "ms", or empty. Shown after the number; never part of the value.
    QString unit;

    // A better control than the type alone would give: a grid of nine
    // anchors rather than nine names in a row, a list of the fonts on this
    // machine rather than a box to type one into.
    //
    // Empty, which is the usual case, means the editor builds whatever the
    // type calls for. That is what keeps adding a property free: naming a
    // control here is the one thing that reaches the editor's code, and only
    // for the handful of properties that deserve better.
    QString control;

    // A property that only means anything while another property on the same
    // layer holds one of a few values: the caret belongs to the typewriter,
    // the bounce to the words that pop in. Empty, the usual case, means the
    // property always applies.
    //
    // The editor leaves out a row whose condition is not met, so a setting
    // that would do nothing is not offered. It is still a property like any
    // other: it keeps its value, and a document that holds it is not changed
    // by the condition being false.
    QString dependsOnKey;
    QStringList dependsOnValues;

    // A second such condition, both to hold: a card's own colour means
    // something only with a card and with "custom" chosen.
    QString alsoDependsOnKey;
    QStringList alsoDependsOnValues;

    // Other properties on the same layer, and the values of each that leave
    // this one nothing to do: the colour of an edge there is none of.
    QList<std::pair<QString, QStringList>> idleWhile;

    // A setting only some shaders answer: a shader layer names the ones
    // its shader does in its `features`, a list with commas, and the rest
    // are not offered. Several joined by | are any of them. Empty, the
    // usual case, means it always applies.
    QString needsFeature;

    // Features any one of which makes the setting apply whatever it
    // depends on: a shader that places itself has its place offered
    // without being told not to fill the screen.
    QString enoughFeature;

    // A heading of its own inside the group, for a group that holds more
    // than one kind of thing: the size of the words, then their colours.
    // Empty, the usual case, puts the property under its layer's name.
    QString section;

    // Another name, and another control, while a property on the same
    // layer holds one of a few values: the colour of the line being sung is
    // the colour of the words where there is only ever one line, and the
    // lines under it are the height of a box that shows one line alone.
    QString variantKey;
    QStringList variantValues;
    QString variantLabel;
    QString variantControl;

    [[nodiscard]] bool isNumeric() const;

    // The name and control for a layer holding those values.
    [[nodiscard]] QString labelFor(const QVariantMap& values) const;
    [[nodiscard]] QString controlFor(const QVariantMap& values) const;

    // True when this property applies to a layer holding those values.
    [[nodiscard]] bool appliesTo(const QVariantMap& values) const;

    // The value as this property's type, with numbers held inside the range.
    //
    // An invalid QVariant means the value cannot be read as this type at all,
    // which is what a document holding a colour where a number belongs gets:
    // it is dropped rather than guessed at.
    [[nodiscard]] QVariant coerce(const QVariant& value) const;
};

// One kind of thing a scene can hold: the words, the backdrop behind them,
// a circle, a drawn path. The registry below is the only place that knows
// which kinds exist, so a new one is an entry here and nothing else.
struct LayerSchema {
    QString type;
    QString label;

    // True for the two every scene has. The rest are added by the user, and
    // a scene that has none of them is a scene with none of them.
    bool inEveryScene = false;

    // False for the one there is exactly one of and which cannot be thrown
    // away: the words are what this application is for.
    bool removable = true;

    QList<PropertySpec> properties;

    // Null when this layer has no such property, which is how an unknown key
    // in a saved document is recognised.
    [[nodiscard]] const PropertySpec* property(const QString& key) const;

    // Every property with its default, which is what a document is read on
    // top of.
    [[nodiscard]] QVariantMap defaults() const;
};

class StyleSchema {
public:
    StyleSchema() = default;

    [[nodiscard]] const QList<LayerSchema>& layers() const;
    [[nodiscard]] const LayerSchema* layer(const QString& type) const;

    // The editor's categories, in the order to show them.
    [[nodiscard]] const QList<GroupSpec>& groups() const;
    [[nodiscard]] QString groupLabel(const QString& id) const;

    // Used by the schema's own test, which is the thing that has to be able
    // to build one.
    void addLayer(LayerSchema layer);
    void addGroup(GroupSpec group);

private:
    QList<LayerSchema> m_layers;
    QList<GroupSpec> m_groups;
};

// What a lyric style is called where somebody has to read it. The id itself
// for one nobody has named, which is what a document from a newer version
// would hold.
[[nodiscard]] QString lyricStyleLabel(const QString& id);

// What to call a card the words can sit in, by the id the document holds.
[[nodiscard]] QString cardStyleLabel(const QString& id);

// Cards still being worked on: drawn as ever for anyone who has one chosen,
// but not offered in the settings until they are finished.
[[nodiscard]] QStringList demoCardStyles();

// The schema this build knows. A constant table, built once and never
// changed, so there is nothing here for anybody to own.
[[nodiscard]] const StyleSchema& styleSchema();

// The two every scene has. Everything else is added by the user and named
// after its type with a number after it.
inline constexpr const char* kBackgroundLayerId = "background";
inline constexpr const char* kLyricsLayerId = "lyrics";

// The kinds of thing that can be added to a scene.
inline constexpr const char* kCircleType = "circle";
inline constexpr const char* kRingType = "ring";
inline constexpr const char* kRectangleType = "rectangle";
inline constexpr const char* kPathType = "path";
inline constexpr const char* kImageType = "image";
inline constexpr const char* kStringsType = "strings";
inline constexpr const char* kRecordType = "record";
inline constexpr const char* kSpectrumType = "spectrum";
// The spectrum as a small device with knobs and a board of lamps: a row of
// bars like the one above, measured the same way, drawn as a thing that
// stands somewhere on the screen.
inline constexpr const char* kSpectrumDeviceType = "spectrumDevice";
inline constexpr const char* kParticlesType = "particles";
inline constexpr const char* kInkType = "ink";
inline constexpr const char* kLightsType = "lights";
inline constexpr const char* kPixelHeartType = "pixelHeart";

// A shader written for Shadertoy, run over the whole screen with the sound
// handed to it the way Shadertoy hands it.
inline constexpr const char* kShadertoyType = "shadertoy";

// Not a thing in the scene but a pass over all of it: whatever is drawn over
// the wallpaper, its bright parts spread out as a glow. The view draws it;
// the first enabled one in a scene is the one that counts.
inline constexpr const char* kBloomType = "bloom";

// Group ids, named so that a property spec cannot refer to a group that does
// not exist without the compiler saying so.
inline constexpr const char* kGroupLyricStyle = "lyricStyle";
inline constexpr const char* kGroupCards = "cards";
inline constexpr const char* kGroupPosition = "position";
// Where a thing in the scene is, how big and how solid: what is reached
// for first, so a tab of its own.
inline constexpr const char* kGroupPlace = "place";
inline constexpr const char* kGroupText = "text";
inline constexpr const char* kGroupColors = "colors";
inline constexpr const char* kGroupAnimation = "animation";
inline constexpr const char* kGroupLayout = "layout";
inline constexpr const char* kGroupShape = "shape";

// The numbers behind an effect rather than the look of it: offered last,
// and only by the things that have any.
inline constexpr const char* kGroupAdvanced = "advanced";

}  // namespace lw::style
