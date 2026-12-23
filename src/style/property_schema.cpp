#include "style/property_schema.h"

#include "style/concert_lights.h"
#include "style/ink_flow.h"
#include "style/particle_ring.h"
#include "style/pixel_heart.h"
#include "style/wave_strings.h"

#include <QColor>
#include <QHash>

#include <algorithm>

namespace lw::style {
namespace {

// Three conditions that are no property of their own but worked out from
// several: the layout the words are in, a card's or the chosen style's; the
// edge round the letters, except on the stack of cards, whose cards are
// printed in its colour whether the letters have an edge or not; and the card
// as it is drawn, for one whose looks are not made of the same thing.
constexpr char kWordsLayout[] = "wordsLayout";
constexpr char kWordsEdge[] = "wordsEdge";
constexpr char kCardDrawn[] = "cardDrawn";

// Builders, so that the table below reads as a list of properties rather
// than a list of struct initialisers.

[[nodiscard]] PropertySpec boolean(const char* key,
                                   const char* label,
                                   const char* group,
                                   bool defaultValue) {
    PropertySpec spec;
    spec.key = QString::fromUtf8(key);
    spec.type = PropertyType::Bool;
    spec.label = QString::fromUtf8(label);
    spec.group = QString::fromUtf8(group);
    spec.defaultValue = defaultValue;
    return spec;
}

[[nodiscard]] PropertySpec integer(const char* key,
                                   const char* label,
                                   const char* group,
                                   int defaultValue,
                                   int minimum,
                                   int maximum,
                                   int step = 1,
                                   const char* unit = "") {
    PropertySpec spec;
    spec.key = QString::fromUtf8(key);
    spec.type = PropertyType::Int;
    spec.label = QString::fromUtf8(label);
    spec.group = QString::fromUtf8(group);
    spec.defaultValue = defaultValue;
    spec.minimum = minimum;
    spec.maximum = maximum;
    spec.step = step;
    spec.unit = QString::fromUtf8(unit);
    return spec;
}

[[nodiscard]] PropertySpec real(const char* key,
                                const char* label,
                                const char* group,
                                qreal defaultValue,
                                qreal minimum,
                                qreal maximum,
                                qreal step = 0.01,
                                const char* unit = "") {
    PropertySpec spec;
    spec.key = QString::fromUtf8(key);
    spec.type = PropertyType::Real;
    spec.label = QString::fromUtf8(label);
    spec.group = QString::fromUtf8(group);
    spec.defaultValue = defaultValue;
    spec.minimum = minimum;
    spec.maximum = maximum;
    spec.step = step;
    spec.unit = QString::fromUtf8(unit);
    return spec;
}

[[nodiscard]] PropertySpec color(const char* key,
                                 const char* label,
                                 const char* group,
                                 const char* defaultValue) {
    PropertySpec spec;
    spec.key = QString::fromUtf8(key);
    spec.type = PropertyType::Color;
    spec.label = QString::fromUtf8(label);
    spec.group = QString::fromUtf8(group);
    spec.defaultValue = QColor::fromString(QString::fromUtf8(defaultValue));
    return spec;
}

[[nodiscard]] PropertySpec choice(const char* key,
                                  const char* label,
                                  const char* group,
                                  const char* defaultValue,
                                  const QStringList& options) {
    PropertySpec spec;
    spec.key = QString::fromUtf8(key);
    spec.type = PropertyType::Enum;
    spec.label = QString::fromUtf8(label);
    spec.group = QString::fromUtf8(group);
    spec.defaultValue = QString::fromUtf8(defaultValue);
    spec.options = options;
    return spec;
}

// Asks the editor for a particular control rather than the one the type
// would give. Wrapped around a property rather than passed to every builder,
// because almost nothing needs it.
[[nodiscard]] PropertySpec shownAs(PropertySpec spec, const char* control) {
    spec.control = QString::fromUtf8(control);
    return spec;
}

// Says that a property is one only some shaders answer.
// Offered, whatever it depends on, to a shader that places itself.
[[nodiscard]] PropertySpec placedBy(PropertySpec spec) {
    spec.enoughFeature = QStringLiteral("place|box|across");
    return spec;
}

[[nodiscard]] PropertySpec ifShaderHas(PropertySpec spec, const char* feature) {
    spec.needsFeature = QString::fromUtf8(feature);
    return spec;
}

// Says that a property means nothing while another one holds one of these
// values, whatever else it depends on.
[[nodiscard]] PropertySpec notWhile(PropertySpec spec, const char* key, const QStringList& values) {
    spec.idleWhile.append({QString::fromUtf8(key), values});
    return spec;
}

// Says that a property only means anything while another one holds one of
// these values.
[[nodiscard]] PropertySpec onlyFor(PropertySpec spec, const char* key, const QStringList& values) {
    spec.dependsOnKey = QString::fromUtf8(key);
    spec.dependsOnValues = values;
    return spec;
}

[[nodiscard]] PropertySpec text(const char* key,
                                const char* label,
                                const char* group,
                                const char* defaultValue) {
    PropertySpec spec;
    spec.key = QString::fromUtf8(key);
    spec.type = PropertyType::Text;
    spec.label = QString::fromUtf8(label);
    spec.group = QString::fromUtf8(group);
    spec.defaultValue = QString::fromUtf8(defaultValue);
    return spec;
}

// Where the box sits in the area left over once the margins and the icon
// columns are taken off. Nine of them, which is what a preset grid offers.
const QStringList& anchors() {
    static const QStringList values = {
        QStringLiteral("topLeft"),
        QStringLiteral("top"),
        QStringLiteral("topRight"),
        QStringLiteral("left"),
        QStringLiteral("center"),
        QStringLiteral("right"),
        QStringLiteral("bottomLeft"),
        QStringLiteral("bottom"),
        QStringLiteral("bottomRight"),
    };
    return values;
}

const QStringList& alignments() {
    static const QStringList values = {
        QStringLiteral("left"),
        QStringLiteral("center"),
        QStringLiteral("right"),
    };
    return values;
}

// How the strings are coloured. Calm is three soft neighbours of the
// colour chosen; the others are for somebody who wants to be seen.
// The ways ink can be coloured: one of your own, a soft palette, or the
// colours of the album art or the wallpaper. There is no white, because
// white ink on white paper is nothing at all — the paper is a setting of
// its own instead.
const QStringList& inkColours() {
    static const QStringList values = {
        QStringLiteral("single"),
        QStringLiteral("palette"),
        QStringLiteral("gradient"),
        QStringLiteral("album"),
        QStringLiteral("wallpaper"),
    };
    return values;
}

// The ways a ring can be coloured: the same as a set of strings, less the
// one that gives every string its own, because a ring has no strings.
const QStringList& ringColours() {
    static const QStringList values = {
        QStringLiteral("white"),
        QStringLiteral("single"),
        QStringLiteral("gradient"),
        QStringLiteral("album"),
        QStringLiteral("wallpaper"),
    };
    return values;
}

// A pixel heart's: the colour it is given, the one that stands out most
// against the wallpaper, or the album's.
const QStringList& heartColours() {
    static const QStringList values = {
        QStringLiteral("single"),
        QStringLiteral("contrast"),
        QStringLiteral("album"),
    };
    return values;
}

const QStringList& stringColours() {
    static const QStringList values = {
        QStringLiteral("white"),
        QStringLiteral("single"),
        QStringLiteral("palette"),
        QStringLiteral("gradient"),
        QStringLiteral("album"),
        QStringLiteral("wallpaper"),
    };
    return values;
}

// How a shape is mixed with what is already there. Added light is what a
// glowing thing does over a dark wallpaper, which is most of what these
// are for.
const QStringList& blendModes() {
    static const QStringList values = {
        QStringLiteral("normal"),
        QStringLiteral("add"),
    };
    return values;
}

// How a line is kept apart from the wallpaper behind it. A shadow is a
// second copy of the words offset by a pixel or two; an outline is drawn
// around them.
const QStringList& textEffects() {
    static const QStringList values = {
        QStringLiteral("none"),
        QStringLiteral("shadow"),
        QStringLiteral("outline"),
    };
    return values;
}

// What happens when the current line changes. Each one is a superset of the
// one before it, so turning the transition down is turning movement off a
// step at a time rather than swapping one effect for another.
const QStringList& transitions() {
    static const QStringList values = {
        QStringLiteral("none"),   // everything snaps
        QStringLiteral("fade"),   // the words fade, the column snaps
        QStringLiteral("slide"),  // the column travels as well
        QStringLiteral("scale"),  // and the line grows into place
    };
    return values;
}

// Spelled as QML spells them, so that the view maps a name to a curve by
// looking it up rather than by a list of its own.
const QStringList& easings() {
    static const QStringList values = {
        QStringLiteral("Linear"),
        QStringLiteral("InQuad"),
        QStringLiteral("OutQuad"),
        QStringLiteral("InOutQuad"),
        QStringLiteral("OutCubic"),
        QStringLiteral("InOutCubic"),
        QStringLiteral("OutBack"),
    };
    return values;
}

[[nodiscard]] LayerSchema backgroundLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kBackgroundLayerId);
    layer.label = QStringLiteral("Background");
    layer.inEveryScene = true;
    // With no dim there is nothing to colour, pad or soften.
    layer.properties = {
        notWhile(color("dimColor", "Dim colour", kGroupColors, "#000000"), "dimOpacity",
                 {QStringLiteral("0")}),
        real("dimOpacity", "Background dim", kGroupLayout, 0.0, 0.0, 1.0),
        notWhile(integer("dimPadPx", "Dim padding", kGroupLayout, 24, 0, 400, 2, "px"), "dimOpacity",
                 {QStringLiteral("0")}),
        notWhile(real("dimFeather", "Dim softness", kGroupLayout, 0.25, 0.0, 0.5), "dimOpacity",
                 {QStringLiteral("0")}),
    };
    return layer;
}

// The ways the words themselves can be shown. The theme decides what is
// around them; this decides what they do.
//
// Each one is a component of its own in the view, found by the id here, so
// adding one is adding an entry here and a file beside the others.
[[nodiscard]] QStringList lyricStyles() {
    // In the order the gallery shows them: the ones people reach for in lyric
    // players and lyric videos, and the ones that catch the eye, before the
    // quiet ones. No words at all, which has nothing to show there, is first
    // here and a button over the gallery.
    return {QStringLiteral("none"),
            QStringLiteral("spotlight"),
            QStringLiteral("neon"),
            QStringLiteral("slab"),
            QStringLiteral("chat"),
            QStringLiteral("poster"),
            QStringLiteral("list"),
            QStringLiteral("karaoke"),
            QStringLiteral("keyword"),
            QStringLiteral("flap"),
            QStringLiteral("ransom"),
            QStringLiteral("wall"),
            QStringLiteral("focus"),
            QStringLiteral("depth"),
            QStringLiteral("highlighter"),
            QStringLiteral("echo"),
            QStringLiteral("cutout"),
            QStringLiteral("credits"),
            QStringLiteral("swiss"),
            QStringLiteral("inverted"),
            QStringLiteral("stack"),
            QStringLiteral("tower"),
            QStringLiteral("pop"),
            QStringLiteral("composition"),
            QStringLiteral("typewriter"),
            QStringLiteral("subtitle"),
            QStringLiteral("twoline"),
            QStringLiteral("ghost"),
            QStringLiteral("single"),
            QStringLiteral("fade"),
            QStringLiteral("split"),
            QStringLiteral("rail"),
            QStringLiteral("redacted")};
}

// The styles that change only when a line starts and are drawn in colours
// of their own besides the words': an accent, a paper and a dark panel.
// They never say which word is being sung, because the lyrics say when a
// line starts and nothing more.
[[nodiscard]] QStringList lineStyles() {
    return {QStringLiteral("slab"),     QStringLiteral("tower"),   QStringLiteral("keyword"),
            QStringLiteral("cutout"),   QStringLiteral("rail"),    QStringLiteral("wall"),
            QStringLiteral("swiss"),    QStringLiteral("credits"), QStringLiteral("inverted"),
            QStringLiteral("split"),    QStringLiteral("ransom"),  QStringLiteral("ghost"),
            QStringLiteral("redacted"), QStringLiteral("highlighter"), QStringLiteral("echo")};
}

// Of those, the ones that use the accent. The cut-out and the line turned
// inside out show the wallpaper through their letters, and the rail, the
// ghost and the struck-out line are all in the words' own colours.
[[nodiscard]] QStringList withAccent() {
    QStringList styles = lineStyles();
    for (const char* own : {"cutout", "inverted", "rail", "ghost", "redacted"}) {
        styles.removeAll(QString::fromLatin1(own));
    }
    return styles;
}

// Of those, the ones with a paper: a block, a sheet or the scraps of one.
[[nodiscard]] QStringList withPaper() {
    return {QStringLiteral("slab"), QStringLiteral("ransom"), QStringLiteral("highlighter")};
}

// And the ones with a dark panel: a block, a plate or a band.
[[nodiscard]] QStringList withPanel() {
    return {QStringLiteral("slab"), QStringLiteral("cutout"), QStringLiteral("redacted"),
            QStringLiteral("ransom")};
}

// The cards the words can sit in, with the album art beside them: none, or
// one of a few looks. Every one of them is drawn live -- the art of the song
// that is playing and its words as they are sung -- and nothing of either
// is kept or saved anywhere.
//
// In the order the gallery shows them: records, glass panels, neon and tapes,
// which is what people pick for a player on their desktop, and the ones that
// catch the eye, before the quiet ones. The ones held back come last.
[[nodiscard]] QStringList cardStyles() {
    return {QStringLiteral("none"),
            QStringLiteral("vinyl"),
            QStringLiteral("glass"),
            QStringLiteral("cyber"),
            QStringLiteral("gradient"),
            QStringLiteral("tape"),
            QStringLiteral("player"),
            QStringLiteral("pocket"),
            QStringLiteral("polaroid"),
            QStringLiteral("capsule"),
            QStringLiteral("marquee"),
            QStringLiteral("seven"),
            QStringLiteral("float"),
            QStringLiteral("aura"),
            QStringLiteral("led"),
            QStringLiteral("ticket"),
            QStringLiteral("festival"),
            QStringLiteral("cinema"),
            QStringLiteral("jukebox"),
            QStringLiteral("terminal"),
            QStringLiteral("newspaper"),
            QStringLiteral("palette"),
            QStringLiteral("strip"),
            QStringLiteral("minimal"),
            QStringLiteral("psych"),
            QStringLiteral("fold"),
            QStringLiteral("brutal"),
            QStringLiteral("zine"),
            QStringLiteral("swiss"),
            QStringLiteral("letterpress"),
            QStringLiteral("booklet"),
            QStringLiteral("sheet"),
            QStringLiteral("letter"),
            QStringLiteral("cd"),
            QStringLiteral("note"),
            QStringLiteral("holo"),
            QStringLiteral("hifi"),
            QStringLiteral("deck"),
            QStringLiteral("vu"),
            QStringLiteral("pass"),
            QStringLiteral("setlist"),
            QStringLiteral("cassette"),
            QStringLiteral("receipt")};
}

[[nodiscard]] QStringList withCards() {
    QStringList styles = cardStyles();
    styles.removeAll(QStringLiteral("none"));
    return styles;
}

// The cards that can blend with the desktop. Not the screens and lamps,
// which give light rather than catch it, nor glass, which shows what is
// behind it already, nor the hard-edged graphic one; LyricCard.qml keeps the
// same list. The capsule is glass in the one look and a plain pill in the
// other, which can.
[[nodiscard]] QStringList withBlending() {
    QStringList styles = withCards();
    for (const char* own : {"terminal", "cyber", "led", "glass", "capsule", "brutal"}) {
        styles.removeAll(QString::fromLatin1(own));
    }
    styles.append(QStringLiteral("capsuleclassic"));
    return styles;
}

// The lyric layout each card shows its words in, as card_specs.js has it; a
// test holds the two together. What a card's words do as they change is
// decided by this, not by the style chosen for words on the wallpaper. The
// folded newspaper lays its words out in a way no lyric style does, and so do
// the cards that set the line being sung large with the others small beside it
// (lead), as a poster's rows (set), on a sign's or a board's (board) and on
// strips of paper (strips).
[[nodiscard]] QString layoutOfCard(const QString& card, const QString& cyberLook) {
    static const QHash<QString, QString> layouts = {
        {QStringLiteral("vinyl"), QStringLiteral("lead")},
        {QStringLiteral("glass"), QStringLiteral("lead")},
        {QStringLiteral("polaroid"), QStringLiteral("lead")},
        {QStringLiteral("letter"), QStringLiteral("list")},
        {QStringLiteral("minimal"), QStringLiteral("lead")},
        {QStringLiteral("cd"), QStringLiteral("list")},
        {QStringLiteral("ticket"), QStringLiteral("lead")},
        {QStringLiteral("cinema"), QStringLiteral("subtitle")},
        {QStringLiteral("cyber"), QStringLiteral("lead")},
        {QStringLiteral("note"), QStringLiteral("typewriter")},
        {QStringLiteral("cassette"), QStringLiteral("single")},
        {QStringLiteral("receipt"), QStringLiteral("list")},
        {QStringLiteral("booklet"), QStringLiteral("list")},
        {QStringLiteral("aura"), QStringLiteral("depth")},
        {QStringLiteral("gradient"), QStringLiteral("lead")},
        {QStringLiteral("led"), QStringLiteral("board")},
        {QStringLiteral("terminal"), QStringLiteral("typewriter")},
        {QStringLiteral("pocket"), QStringLiteral("karaoke")},
        {QStringLiteral("holo"), QStringLiteral("fade")},
        {QStringLiteral("strip"), QStringLiteral("lead")},
        {QStringLiteral("brutal"), QStringLiteral("set")},
        {QStringLiteral("hifi"), QStringLiteral("spotlight")},
        {QStringLiteral("newspaper"), QStringLiteral("lead")},
        {QStringLiteral("fold"), QStringLiteral("fold")},
        {QStringLiteral("tape"), QStringLiteral("lead")},
        {QStringLiteral("player"), QStringLiteral("lead")},
        {QStringLiteral("deck"), QStringLiteral("twoline")},
        {QStringLiteral("setlist"), QStringLiteral("list")},
        {QStringLiteral("capsule"), QStringLiteral("fade")},
        {QStringLiteral("festival"), QStringLiteral("set")},
        {QStringLiteral("pass"), QStringLiteral("list")},
        {QStringLiteral("swiss"), QStringLiteral("lead")},
        {QStringLiteral("float"), QStringLiteral("lead")},
        {QStringLiteral("marquee"), QStringLiteral("board")},
        {QStringLiteral("letterpress"), QStringLiteral("set")},
        {QStringLiteral("jukebox"), QStringLiteral("lead")},
        {QStringLiteral("zine"), QStringLiteral("strips")},
        {QStringLiteral("psych"), QStringLiteral("lead")},
        {QStringLiteral("palette"), QStringLiteral("lead")},
        {QStringLiteral("seven"), QStringLiteral("lead")},
        {QStringLiteral("vu"), QStringLiteral("list")},
        {QStringLiteral("sheet"), QStringLiteral("lead")},
    };
    if (card == QStringLiteral("cyber") && cyberLook == QStringLiteral("shard")) {
        return QStringLiteral("list");
    }
    if (card == QStringLiteral("cyber") && cyberLook == QStringLiteral("sign")) {
        return QStringLiteral("neon");
    }
    return layouts.value(card);
}

// The cards whose corners follow the Corners setting. The rest are square
// as paper is, cut to a shape of their own, or as round as the thing they
// are, which a few pixels either way would not change.
[[nodiscard]] QStringList withRoundCorners() {
    return {QStringLiteral("vinyl"),
            QStringLiteral("glass"),
            QStringLiteral("ticket"),
            QStringLiteral("aura"),
            QStringLiteral("gradient"),
            QStringLiteral("holo")};
}

// The cards that mix the cover's colour into themselves by so much.
[[nodiscard]] QStringList withCoverTint() {
    return {QStringLiteral("vinyl"),
            QStringLiteral("glass")};
}

// The cards with a colour of their own, not the cover's: a lamp's amber, a
// screen's cyan, a dial's blue, a white shell. They can keep it, take the
// album's or take one chosen.
[[nodiscard]] QStringList withOwnColour() {
    return {QStringLiteral("cyber"),
            QStringLiteral("led"),
            QStringLiteral("hifi"),
            QStringLiteral("deck"),
            QStringLiteral("cassette")};
}

// The cards that are the album's colour as drawn. They can stay so or take
// one chosen.
[[nodiscard]] QStringList withAlbumColour() {
    return {QStringLiteral("terminal"),
            QStringLiteral("vinyl"),
            QStringLiteral("glass"),
            QStringLiteral("brutal"),
            QStringLiteral("tape"),
            QStringLiteral("player"),
            QStringLiteral("capsule"),
            QStringLiteral("festival"),
            QStringLiteral("pass"),
            QStringLiteral("swiss"),
            QStringLiteral("float"),
            QStringLiteral("jukebox"),
            QStringLiteral("seven")};
}

[[nodiscard]] QStringList albumOrChosen() {
    return {QStringLiteral("album"), QStringLiteral("custom")};
}

// A card sets the words' type, colours and edge itself, so the settings for
// them are for words without one.
[[nodiscard]] QStringList withoutCard() {
    return {QStringLiteral("none")};
}

// Where a card's colour comes from: as the card is drawn, from the album's
// cover, or one of the user's.
[[nodiscard]] QStringList cardColours() {
    return {QStringLiteral("own"), QStringLiteral("album"), QStringLiteral("custom")};
}

[[nodiscard]] PropertySpec alsoFor(PropertySpec spec, const char* key, const QStringList& values) {
    spec.alsoDependsOnKey = QString::fromUtf8(key);
    spec.alsoDependsOnValues = values;
    return spec;
}

[[nodiscard]] PropertySpec under(PropertySpec spec, const char* section) {
    spec.section = QString::fromUtf8(section);
    return spec;
}

[[nodiscard]] PropertySpec otherwiseFor(PropertySpec spec, const char* key, const QStringList& values,
                                        const char* label, const char* control = "") {
    spec.variantKey = QString::fromUtf8(key);
    spec.variantValues = values;
    spec.variantLabel = QString::fromUtf8(label);
    spec.variantControl = QString::fromUtf8(control);
    return spec;
}

// Which lyric styles read which of the words' settings, as their files do.
// A setting is shown only for the styles that read it: one shown for a
// style that ignores it would be a control that does nothing. Kept by
// hand, from what each file under view/qml/lyricstyles reads, either
// itself or through the lines it is built of; a style that starts or stops
// reading one of these belongs in or out of its list here.
[[nodiscard]] QStringList stylesReading(const char* key) {
    static const QHash<QString, QStringList> readers = {
        {QStringLiteral("fontFamily"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("subtitle"), QStringLiteral("twoline"), QStringLiteral("focus"), QStringLiteral("stack"), QStringLiteral("chat"), QStringLiteral("poster"), QStringLiteral("neon"), QStringLiteral("slab"), QStringLiteral("tower"), QStringLiteral("keyword"), QStringLiteral("cutout"), QStringLiteral("rail"), QStringLiteral("wall"), QStringLiteral("swiss"), QStringLiteral("credits"), QStringLiteral("inverted"), QStringLiteral("split"), QStringLiteral("ghost"), QStringLiteral("redacted"), QStringLiteral("highlighter"), QStringLiteral("echo")}},
        {QStringLiteral("fontWeight"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("subtitle"), QStringLiteral("twoline"), QStringLiteral("focus"), QStringLiteral("stack"), QStringLiteral("chat"), QStringLiteral("neon")}},
        {QStringLiteral("textAlignment"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("focus"), QStringLiteral("stack"), QStringLiteral("poster"), QStringLiteral("neon"), QStringLiteral("tower"), QStringLiteral("keyword"), QStringLiteral("inverted"), QStringLiteral("highlighter")}},
        {QStringLiteral("activeScale"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("subtitle"), QStringLiteral("twoline"), QStringLiteral("focus"), QStringLiteral("stack"), QStringLiteral("chat"), QStringLiteral("flap"), QStringLiteral("neon")}},
        {QStringLiteral("inactiveScale"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("composition"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("twoline")}},
        {QStringLiteral("lineSpacingPx"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("composition"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("twoline"), QStringLiteral("stack")}},
        {QStringLiteral("maxWrappedRows"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("focus"), QStringLiteral("chat"), QStringLiteral("neon")}},
        {QStringLiteral("textEffect"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("twoline"), QStringLiteral("focus"), QStringLiteral("stack"), QStringLiteral("poster"), QStringLiteral("tower"), QStringLiteral("keyword"), QStringLiteral("rail"), QStringLiteral("wall"), QStringLiteral("swiss"), QStringLiteral("credits"), QStringLiteral("split"), QStringLiteral("ghost"), QStringLiteral("redacted"), QStringLiteral("echo")}},
        {QStringLiteral("shadowColor"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("twoline"), QStringLiteral("focus"), QStringLiteral("stack"), QStringLiteral("poster"), QStringLiteral("tower"), QStringLiteral("keyword"), QStringLiteral("rail"), QStringLiteral("wall"), QStringLiteral("swiss"), QStringLiteral("credits"), QStringLiteral("split"), QStringLiteral("ghost"), QStringLiteral("redacted"), QStringLiteral("echo")}},
        {QStringLiteral("shadowOpacity"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("twoline"), QStringLiteral("focus"), QStringLiteral("poster"), QStringLiteral("tower"), QStringLiteral("keyword"), QStringLiteral("rail"), QStringLiteral("wall"), QStringLiteral("swiss"), QStringLiteral("credits"), QStringLiteral("split"), QStringLiteral("ghost"), QStringLiteral("redacted"), QStringLiteral("echo")}},
        {QStringLiteral("shadowOffsetPx"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("single"), QStringLiteral("pop"), QStringLiteral("composition"), QStringLiteral("fade"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("twoline"), QStringLiteral("focus")}},
        {QStringLiteral("edgeFadePx"),
         {QStringLiteral("list"), QStringLiteral("depth"), QStringLiteral("chat")}},
        {QStringLiteral("inactiveOpacity"),
         {QStringLiteral("list"), QStringLiteral("karaoke"), QStringLiteral("typewriter"), QStringLiteral("composition"), QStringLiteral("depth"), QStringLiteral("spotlight"), QStringLiteral("twoline"), QStringLiteral("rail"), QStringLiteral("wall"), QStringLiteral("swiss"), QStringLiteral("ghost"),
          // A card's own way of showing its words, not a style to choose.
          QStringLiteral("lead")}},
    };
    return readers.value(QString::fromLatin1(key));
}

// How much the words that pop in move as they arrive.
// The styles that draw words at all.
[[nodiscard]] QStringList withWords() {
    QStringList styles = lyricStyles();
    styles.removeAll(QStringLiteral("none"));
    return styles;
}

// The styles that draw the line being sung and the others around it in
// colours of their own, so both can be chosen.
[[nodiscard]] QStringList withTwoColours() {
    return {QStringLiteral("list"),    QStringLiteral("karaoke"), QStringLiteral("typewriter"),
            QStringLiteral("composition"), QStringLiteral("depth"), QStringLiteral("spotlight"),
            QStringLiteral("twoline"), QStringLiteral("stack"),   QStringLiteral("rail"),
            QStringLiteral("swiss"),   QStringLiteral("ghost")};
}

// The styles whose words are drawn in a colour that can be chosen. The rest
// are colours of their own the words cannot be pulled out of without
// spoiling them: the chat's bubbles, the scraps of a ransom note, a block
// printed in two colours, letters cut through a panel, ink picked to read
// on the paper under it, the wall's one lit line, the wallpaper's own
// colours turned inside out.
[[nodiscard]] QStringList withTextColour() {
    QStringList styles = withWords();
    for (const char* own : {"chat", "slab", "ransom", "cutout", "highlighter", "wall", "inverted"}) {
        styles.removeAll(QString::fromLatin1(own));
    }
    return styles;
}

[[nodiscard]] QStringList withOneColour() {
    QStringList styles = withTextColour();
    for (const QString& both : withTwoColours()) {
        styles.removeAll(both);
    }
    return styles;
}

// The styles that keep lines above and below the one being sung in the box,
// so are made taller by saying how many. The rest show a line at a time,
// and the box is simply so many rows tall.
[[nodiscard]] QStringList withLinesAround() {
    return {QStringLiteral("list"), QStringLiteral("depth"), QStringLiteral("chat")};
}

[[nodiscard]] QStringList withoutLinesAround() {
    QStringList styles = withWords();
    for (const QString& around : withLinesAround()) {
        styles.removeAll(around);
    }
    return styles;
}

[[nodiscard]] QStringList bounces() {
    return {QStringLiteral("none"), QStringLiteral("subtle"), QStringLiteral("playful")};
}

[[nodiscard]] LayerSchema lyricsLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kLyricsLayerId);
    layer.label = QStringLiteral("Lyrics");

    // There is one and it stays: the words are what this application is
    // for, and a scene without them is a wallpaper.
    layer.inEveryScene = true;
    layer.removable = false;
    layer.properties = {
        // How the words are shown, which is chosen apart from the theme:
        // any look can be drawn in any of these.
        under(shownAs(choice("lyricStyle", "Style", kGroupLyricStyle, "list", lyricStyles()), "cards"), "Size"),

        // What is changed most, first and together: how big the words are
        // and what colour. The box is as wide as a share of the screen and
        // as tall as so many rows of text, which is what the handles on the
        // preview drag too; a style that keeps lines above and below the
        // one being sung is made taller by how many of each.
        under(onlyFor(real("widthFraction", "Width", kGroupLyricStyle, 0.62, 0.1, 1.0), "cardStyle",
                      withoutCard()), "Size"),
        under(alsoFor(onlyFor(integer("linesAbove", "Lines above", kGroupLyricStyle, 3, 0, 12), "lyricStyle",
                              withLinesAround()), "cardStyle", withoutCard()), "Size"),
        under(otherwiseFor(alsoFor(onlyFor(integer("linesBelow", "Lines below", kGroupLyricStyle, 4, 0, 12),
                                           "lyricStyle", withWords()), "cardStyle", withoutCard()),
                           "lyricStyle", withoutLinesAround(), "Height", "rows"), "Size"),
        under(onlyFor(integer("fontSizePx", "Text size", kGroupLyricStyle, 48, 8, 400, 1, "px"), "cardStyle",
                      withoutCard()), "Size"),

        // The line being sung, and the others where there are others; a
        // style with only ever one line has one colour, its words'.
        // Not while the album art gives it.
        notWhile(under(otherwiseFor(alsoFor(onlyFor(color("activeColor", "Active line", kGroupLyricStyle,
                                                          "#ffffff"),
                                                    "lyricStyle", withTextColour()),
                                            "cardStyle", withoutCard()),
                                    "lyricStyle", withOneColour(), "Text colour"),
                       "Colour"),
                 "useAlbumArtColor", {QStringLiteral("true")}),
        under(alsoFor(onlyFor(color("inactiveColor", "Other lines", kGroupLyricStyle, "#ffffff"), "lyricStyle",
                              withTwoColours()), "cardStyle", withoutCard()), "Colour"),
        // Taking the colour from the album art is a choice about colour, so
        // it sits with the colours rather than off on its own.
        under(alsoFor(onlyFor(boolean("useAlbumArtColor", "Colour from the album art", kGroupLyricStyle, false),
                              "lyricStyle", withTextColour()), "cardStyle", withoutCard()), "Colour"),

        // The song's name and singer above the words, whichever layout they
        // are in. A card shows its own, so this is for words without one.
        under(onlyFor(boolean("showTrackLine", "Song name and artist", kGroupLyricStyle, false), "cardStyle",
                      withoutCard()), "Options"),

        // What each of them adds. A setting shown for every style would be
        // a setting that does nothing in most of them, so these are few and
        // each belongs to one: the caret to the typewriter, the bounce to
        // the words that pop in.
        under(onlyFor(boolean("showCaret", "Caret", kGroupLyricStyle, true),
                      "lyricStyle",
                      {QStringLiteral("typewriter")}), "Options"),
        under(onlyFor(choice("bounce", "Bounce", kGroupLyricStyle, "subtle", bounces()),
                      "lyricStyle",
                      {QStringLiteral("pop")}), "Options"),

        // The card the words sit in, under the album art, chosen from cards
        // of its own; and, with one, how tall it is against the screen, how
        // round, how much of a shadow it throws and how much of the cover's
        // colour is in it. Where it goes is where the words go: the position
        // rows move it.
        shownAs(choice("cardStyle", "Card", kGroupCards, "none", cardStyles()), "cards"),
        onlyFor(real("cardSize", "Size", kGroupCards, 0.5, 0.2, 0.95, 0.01),
                "cardStyle",
                withCards()),
        onlyFor(integer("cardRadiusPx", "Corners", kGroupCards, 14, 0, 64, 1, "px"),
                "cardStyle",
                withRoundCorners()),
        // The card's shadow, light and accent taken from the wallpaper, and
        // a frosted pane under a card with no frame, so the card looks as if
        // it lies on this desktop and no other. Off until asked for, but on
        // the floating card and the single, which come with it: see
        // StyleEditor.
        onlyFor(boolean("cardBlend", "Blend with the desktop", kGroupCards, false),
                kCardDrawn,
                withBlending()),
        onlyFor(real("cardTint", "Cover colour", kGroupCards, 0.85, 0.0, 1.0, 0.05),
                "cardStyle",
                withCoverTint()),
        // The card's colour: its own as drawn, the album cover's, or one
        // chosen.
        onlyFor(choice("cardColour", "Colour", kGroupCards, "own", cardColours()),
                "cardStyle",
                withOwnColour()),
        alsoFor(onlyFor(color("cardCustomColour", "Card colour", kGroupCards, "#e2794f"),
                        "cardColour",
                        {QStringLiteral("custom")}),
                "cardStyle",
                withOwnColour()),
        onlyFor(choice("cardColourFrom", "Colour", kGroupCards, "album", albumOrChosen()),
                "cardStyle",
                withAlbumColour()),
        alsoFor(onlyFor(color("cardPickedColour", "Card colour", kGroupCards, "#e2794f"),
                        "cardColourFrom",
                        {QStringLiteral("custom")}),
                "cardStyle",
                withAlbumColour()),

        // The sheet music's notes stepping along with the song, and the
        // psychedelic poster's rings flowing; either may be stilled.
        onlyFor(boolean("cardNotesMove", "Moving notes", kGroupCards, true), "cardStyle",
                {QStringLiteral("sheet")}),
        onlyFor(boolean("cardHypnotic", "Moving rings", kGroupCards, true), "cardStyle",
                {QStringLiteral("psych")}),

        // Where the festival poster puts the cover, shown as pictures: over
        // the whole poster under a dark veil, a round sun, a photo stuck on,
        // or a band across the middle.
        // How the cyberpunk card is drawn, shown as pictures: a netrunner's
        // HUD panel, a data shard, or a neon sign.
        onlyFor(shownAs(choice("cardCyberLook", "Look", kGroupCards, "hud",
                               {QStringLiteral("hud"), QStringLiteral("shard"),
                                QStringLiteral("sign")}),
                        "pictures:cyber-looks"),
                "cardStyle",
                {QStringLiteral("cyber")}),
        // How the tape card is drawn, shown as pictures: a modern deck's
        // window, a clear cassette, or a pocket player.
        onlyFor(shownAs(choice("cardTapeLook", "Look", kGroupCards, "deck",
                               {QStringLiteral("deck"), QStringLiteral("clear"),
                                QStringLiteral("pocket")}),
                        "pictures:tape-looks"),
                "cardStyle",
                {QStringLiteral("tape")}),
        // How the cinema card is drawn, shown as pictures: between black bars
        // with yellow subtitles, or a whole wide frame of film.
        onlyFor(shownAs(choice("cardCinemaLook", "Look", kGroupCards, "classic",
                               {QStringLiteral("classic"), QStringLiteral("wide")}),
                        "pictures:cinema-looks"),
                "cardStyle",
                {QStringLiteral("cinema")}),
        // How the capsule card is drawn, shown as pictures: a flat dark pill,
        // or two drops of glass run into one.
        onlyFor(shownAs(choice("cardCapsuleLook", "Look", kGroupCards, "classic",
                               {QStringLiteral("classic"), QStringLiteral("glass")}),
                        "pictures:capsule-looks"),
                "cardStyle",
                {QStringLiteral("capsule")}),
        onlyFor(shownAs(choice("cardFestivalCover", "Cover", kGroupCards, "hills",
                               {QStringLiteral("hills"), QStringLiteral("backdrop"),
                                QStringLiteral("sun"),
                                QStringLiteral("photo"), QStringLiteral("band")}),
                        "pictures:festival-covers"),
                "cardStyle",
                {QStringLiteral("festival")}),

        // An LED board with no frame and no dark lamps: only the lit ones,
        // so the desktop itself is the board.
        onlyFor(boolean("cardBare", "Lit lamps only", kGroupCards, false), "cardStyle",
                {QStringLiteral("led")}),
        // Each lit lamp in the colour that stands out most from what is
        // behind it there, so the board reads on any wallpaper. That is the
        // wallpaper only where the board is not drawn.
        alsoFor(onlyFor(boolean("cardLedContrast", "Stand out from the wallpaper", kGroupCards, false),
                        "cardBare", {QStringLiteral("true")}),
                "cardStyle", {QStringLiteral("led")}),
        // The unlit lamps' colour, and how much they show.
        // With only the lit ones drawn there are none.
        notWhile(onlyFor(color("cardUnlitColour", "Unlit lamps", kGroupCards, "#ffb03d"), "cardStyle",
                         {QStringLiteral("led")}),
                 "cardBare", {QStringLiteral("true")}),
        notWhile(onlyFor(real("cardUnlitStrength", "Unlit lamps' strength", kGroupCards, 0.07, 0.0, 0.6, 0.01),
                         "cardStyle", {QStringLiteral("led")}),
                 "cardBare", {QStringLiteral("true")}),

        // Position: where the box of words sits.
        shownAs(choice("anchor", "Anchor", kGroupPosition, "center", anchors()), "anchorGrid"),
        // Far enough to carry the box from wherever its anchor puts it to
        // any edge of the screen, whatever the margin and however narrow
        // the box. Half the room, which this used to be, is a wall of its
        // own: it stopped a box that still had screen left to cross.
        real("offsetX", "Nudge across", kGroupPosition, 0.0, -2.0, 2.0, 0.005),
        real("offsetY", "Nudge down", kGroupPosition, 0.0, -2.0, 2.0, 0.005),

        // Where the anchors lay the box out from. It is not a wall: the
        // box can be dragged past it, to the edge of the screen.
        integer("marginPx", "Screen margin", kGroupPosition, 72, 0, 2000, 4, "px"),

        // Text. Large and firm enough to read at a glance across the room,
        // about a twentieth of a 1080p screen's height; the other lines are
        // the same colour, set apart only by being fainter and a little
        // smaller, so the line being sung is the one thing that stands out.
        alsoFor(onlyFor(shownAs(text("fontFamily", "Font", kGroupText, ""), "fontFamily"), "lyricStyle",
                        stylesReading("fontFamily")), "cardStyle", withoutCard()),
        alsoFor(onlyFor(integer("fontWeight", "Weight", kGroupText, 600, 100, 900, 100), "lyricStyle",
                        stylesReading("fontWeight")), "cardStyle", withoutCard()),
        alsoFor(onlyFor(shownAs(choice("textAlignment", "Alignment", kGroupText, "center", alignments()),
                                "alignment"),
                        "lyricStyle", stylesReading("textAlignment")),
                "cardStyle", withoutCard()),
        alsoFor(onlyFor(real("activeScale", "Active line size", kGroupText, 1.0, 0.5, 2.0), "lyricStyle",
                stylesReading("activeScale")), "cardStyle", withoutCard()),
        alsoFor(onlyFor(real("inactiveScale", "Other lines size", kGroupText, 0.92, 0.2, 2.0), "lyricStyle",
                stylesReading("inactiveScale")), "cardStyle", withoutCard()),
        alsoFor(onlyFor(integer("lineSpacingPx", "Line spacing", kGroupText, 14, 0, 200, 1, "px"),
                "lyricStyle", stylesReading("lineSpacingPx")), "cardStyle", withoutCard()),
        alsoFor(onlyFor(integer("maxWrappedRows", "Rows per line", kGroupText, 3, 1, 6), "lyricStyle",
                        stylesReading("maxWrappedRows")), "cardStyle", withoutCard()),


        // Colours.
        // The line styles' own colours. The accent is what the posters
        // print in red by default; it can follow the album art instead.
        notWhile(alsoFor(onlyFor(color("accentColor", "Accent", kGroupColors, "#e3120b"), "lyricStyle",
                                 withAccent()), "cardStyle", withoutCard()),
                 "accentFromAlbum", {QStringLiteral("true")}),
        alsoFor(onlyFor(boolean("accentFromAlbum", "Accent from the album art", kGroupColors, false),
                "lyricStyle", withAccent()), "cardStyle", withoutCard()),
        alsoFor(onlyFor(color("paperColor", "Paper", kGroupColors, "#f4f1ea"), "lyricStyle",
                withPaper()), "cardStyle", withoutCard()),
        alsoFor(onlyFor(color("panelColor", "Panel", kGroupColors, "#0b0b0b"), "lyricStyle",
                withPanel()), "cardStyle", withoutCard()),
        color("statusColor", "Status text", kGroupColors, "#f0f0f0"),

        alsoFor(onlyFor(choice("textEffect", "Edge", kGroupColors, "shadow", textEffects()), "lyricStyle",
                        stylesReading("textEffect")), "cardStyle", withoutCard()),
        // With no edge, nothing to colour; an outline has nowhere to be
        // offset to.
        notWhile(alsoFor(onlyFor(color("shadowColor", "Edge colour", kGroupColors, "#000000"), "lyricStyle",
                                 stylesReading("shadowColor")), "cardStyle", withoutCard()),
                 kWordsEdge, {QStringLiteral("none")}),
        notWhile(alsoFor(onlyFor(real("shadowOpacity", "Edge strength", kGroupColors, 0.5, 0.0, 1.0),
                                 "lyricStyle", stylesReading("shadowOpacity")), "cardStyle", withoutCard()),
                 "textEffect", {QStringLiteral("none")}),
        // Never nothing: a shadow right behind the letters cannot be seen,
        // and its colour and strength would then do nothing either.
        notWhile(alsoFor(onlyFor(integer("shadowOffsetPx", "Shadow offset", kGroupColors, 2, 1, 40, 1, "px"),
                                 "lyricStyle", stylesReading("shadowOffsetPx")), "cardStyle", withoutCard()),
                 "textEffect", {QStringLiteral("none"), QStringLiteral("outline")}),

        // Animation.
        // How one line gives way to the next. How long it takes is for every
        // style, the ones with a timing of their own included: theirs is
        // stretched by it. What it does is the style's own business, so the
        // other two have no row, and are kept for a theme to say.
        shownAs(choice("transition", "Transition", kGroupAnimation, "scale", transitions()), "canvas"),
        notWhile(integer("durationMs", "Duration", kGroupAnimation, 400, 0, 5000, 50, "ms"), kWordsLayout,
                 {QStringLiteral("none")}),
        shownAs(choice("easing", "Easing", kGroupAnimation, "OutCubic", easings()), "canvas"),

        // Layout: how tall the box is and how it ends.
        // A card has an edge fade of its own, sized for its room.
        alsoFor(onlyFor(integer("edgeFadePx", "Edge fade", kGroupLayout, 48, 0, 400, 4, "px"),
                        "lyricStyle", stylesReading("edgeFadePx")),
                "cardStyle", withoutCard()),
        // The psychedelic poster has room for the line being sung and no other,
        // and three more cards write the others themselves, each as its own
        // thing is written.
        notWhile(onlyFor(real("inactiveOpacity", "Other lines fade", kGroupLayout, 0.3, 0.0, 1.0),
                         kWordsLayout, stylesReading("inactiveOpacity")),
                 "cardStyle", {QStringLiteral("psych"), QStringLiteral("newspaper"),
                               QStringLiteral("jukebox"), QStringLiteral("terminal")}),
        real("pausedOpacity", "When paused", kGroupLayout, 0.55, 0.0, 1.0),
        // How the words come and go as a song starts and ends: every style
        // has it, and it is not how one line gives way to the next, so it
        // sits here rather than making an Animation section of its own on
        // styles that have nothing else that moves.
        integer("fadeDurationMs", "Fade in and out", kGroupLayout, 700, 0, 5000, 50, "ms"),
    };
    return layer;
}

// A layer that says where its colour comes from is asked for a colour only
// while that is where it comes from: the one picked while it is one of its
// own, the second while there is a gradient to run to, and a turn of the
// wheel only while there is a hue to turn.
void colouredByMode(LayerSchema& layer) {
    for (PropertySpec& spec : layer.properties) {
        if (spec.key == QStringLiteral("color")) {
            spec = notWhile(spec, "colorMode",
                            {QStringLiteral("white"), QStringLiteral("palette"), QStringLiteral("album"),
                             QStringLiteral("wallpaper"), QStringLiteral("contrast")});
        } else if (spec.key == QStringLiteral("colorTo")) {
            spec = onlyFor(spec, "colorMode", {QStringLiteral("gradient")});
        } else if (spec.key == QStringLiteral("hueShift") || spec.key == QStringLiteral("cycleColors")) {
            spec = notWhile(spec, "colorMode", {QStringLiteral("white")});
        }
    }
}

// What every drawn element has, whatever shape it is.
//
// Position and size are fractions of the screen rather than pixels, so a
// scene made on one monitor is the same scene on another.
void appendCommon(LayerSchema& layer) {
    layer.properties.append({
        real("x", "Across", kGroupPosition, 0.5, -0.5, 1.5, 0.002),
        real("y", "Down", kGroupPosition, 0.5, -0.5, 1.5, 0.002),
        real("rotation", "Rotation", kGroupPosition, 0.0, -180.0, 180.0, 1.0),

        color("color", "Colour", kGroupColors, "#ffffff"),

        // How far round the colour wheel to turn that colour, from nothing
        // to all the way round. A number rather than a colour, so the music
        // can carry it: a reaction moves numbers.
        real("hueShift", "Hue shift", kGroupColors, 0.0, 0.0, 1.0, 0.005),

        real("opacity", "Opacity", kGroupColors, 0.9, 0.0, 1.0),
        choice("blendMode", "Blending", kGroupColors, "normal", blendModes()),
        real("glow", "Glow", kGroupColors, 0.0, 0.0, 1.0),
    });
}

// Takes away the common settings a type of element does not draw with:
// a shape has no blending, an image no colour, a record turns itself. A
// setting left in the panel for one of these would be a control that moves
// nothing.
void withoutCommon(LayerSchema& layer, std::initializer_list<const char*> keys) {
    for (const char* key : keys) {
        const QString name = QString::fromUtf8(key);
        layer.properties.erase(std::remove_if(layer.properties.begin(), layer.properties.end(),
                                              [&name](const PropertySpec& spec) { return spec.key == name; }),
                               layer.properties.end());
    }
}

[[nodiscard]] LayerSchema circleLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kCircleType);
    layer.label = QStringLiteral("Circle");
    layer.properties = {
        real("radius", "Radius", kGroupShape, 0.08, 0.001, 1.5),
    };

    appendCommon(layer);
    withoutCommon(layer, {"blendMode"});
    return layer;
}

[[nodiscard]] LayerSchema ringLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kRingType);
    layer.label = QStringLiteral("Ring");
    layer.properties = {
        real("radius", "Radius", kGroupShape, 0.12, 0.001, 1.5),
        real("thickness", "Thickness", kGroupShape, 0.01, 0.0005, 0.5),
    };

    appendCommon(layer);
    withoutCommon(layer, {"blendMode"});
    return layer;
}

[[nodiscard]] LayerSchema rectangleLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kRectangleType);
    layer.label = QStringLiteral("Rectangle");
    layer.properties = {
        real("width", "Width", kGroupShape, 0.2, 0.001, 2.0),
        real("height", "Height", kGroupShape, 0.1, 0.001, 2.0),
        real("cornerRadius", "Corners", kGroupShape, 0.0, 0.0, 0.5),
    };

    appendCommon(layer);
    withoutCommon(layer, {"blendMode"});
    return layer;
}

[[nodiscard]] LayerSchema pathLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kPathType);
    layer.label = QStringLiteral("Path");
    layer.properties = {
        // Drawn on the canvas rather than typed, so the editor leaves it
        // to the canvas and shows no control for it.
        shownAs(text("points", "Points", kGroupShape, "0.2,0.5 0.5,0.5 0.8,0.5"), "canvas"),

        real("thickness", "Thickness", kGroupShape, 0.006, 0.0005, 0.5),
        boolean("closed", "Closed", kGroupShape, false),
        boolean("filled", "Filled", kGroupShape, false),

        // The wave that travels along the line. Pinned at the ends of an
        // open path, so a line across the screen stays attached to both
        // sides however hard it moves.
        real("wobble", "Wobble", kGroupAnimation, 0.0, 0.0, 0.5),
        real("wobbleWaves", "Wobble waves", kGroupAnimation, 3.0, 0.25, 24.0, 0.25),
        real("wobbleSpeed", "Wobble speed", kGroupAnimation, 1.0, 0.0, 8.0, 0.05),
    };

    appendCommon(layer);
    withoutCommon(layer, {"rotation", "blendMode"});
    return layer;
}

[[nodiscard]] LayerSchema imageLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kImageType);
    layer.label = QStringLiteral("Image");
    layer.properties = {
        text("source", "File", kGroupShape, ""),
        real("width", "Width", kGroupShape, 0.25, 0.001, 2.0),
        real("height", "Height", kGroupShape, 0.25, 0.001, 2.0),
    };

    appendCommon(layer);
    withoutCommon(layer, {"glow", "blendMode", "color", "hueShift"});
    return layer;
}

// Strings held at both ends, struck by the music.
//
// One element rather than one per string: they are a set, they move
// together and they are dragged together, and the number of them is a
// setting like any other.
// The ways a set of strings can be laid out against its wave, and the
// parts of the sound it can follow. Both lists come from the engine so that
// a mode or a source added there is offered here.
[[nodiscard]] QStringList stringModes() {
    return {nameOfStringMode(StringMode::Ribbon),
            nameOfStringMode(StringMode::Fan),
            nameOfStringMode(StringMode::Echo),
            nameOfStringMode(StringMode::Bell)};
}

[[nodiscard]] QStringList audioSources() {
    QStringList names;
    for (const SourceRange& range : sourceRanges()) {
        names.append(nameOfWaveSource(range.source));
    }
    return names;
}

[[nodiscard]] LayerSchema stringsLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kStringsType);
    layer.label = QStringLiteral("Strings");
    layer.properties = {
        real("width", "Length", kGroupShape, 1.0, 0.1, 1.0),
        integer("count", "How many", kGroupShape, 3, 1, 6),

        // Close together, the way strings are. A fraction of the screen's
        // height so a set keeps its proportions on any monitor; the
        // default is about fourteen pixels on a usual one.
        // One string has no other to be apart from.
        notWhile(real("gap", "Spacing", kGroupShape, 0.013, 0.002, 0.12, 0.001), "count",
                 {QStringLiteral("1")}),

        // In pixels of a usual screen, because this is the one number
        // somebody judges by eye rather than by proportion.
        real("thicknessPx", "Thickness", kGroupShape, 1.8, 0.5, 12.0, 0.1, "px"),

        // How many waves fit across them, which is the one number that
        // decides whether this reads as a swell or as a sound wave.
        real("waves", "Waves", kGroupShape, 10.0, 3.0, 30.0, 0.5),

        // How the set is laid out against that one wave.
        choice("stringMode", "Set", kGroupShape, "ribbon", stringModes()),

        // What they listen to, and how far they swing with it. A bell
        // listens to the whole spectrum, so it is not asked.
        onlyFor(choice("audioSource", "Follows", kGroupAnimation, "guitar", audioSources()),
                "stringMode",
                {QStringLiteral("ribbon"), QStringLiteral("fan"), QStringLiteral("echo")}),
        real("amplitude", "Swing", kGroupAnimation, 0.08, 0.002, 0.2, 0.002),

        // And how far they may go however loud it gets, which is what
        // keeps a loud song off the words.
        real("maxHeight", "Maximum height", kGroupAnimation, 0.14, 0.02, 0.2, 0.005),

        // The bell's own: how slowly a sound lets go, how much later the
        // ends hear it than the middle, how strictly it keeps one smooth
        // hump, and how fast the wave under it drifts.
        onlyFor(integer("releaseMs", "Fade", kGroupAnimation, 300, 50, 800, 10, "ms"),
                "stringMode",
                {QStringLiteral("bell")}),
        onlyFor(integer("spreadMs", "Spread", kGroupAnimation, 90, 0, 200, 10, "ms"),
                "stringMode",
                {QStringLiteral("bell")}),
        onlyFor(real("smoothness", "Smoothness", kGroupAnimation, 1.0, 0.0, 1.0, 0.05),
                "stringMode",
                {QStringLiteral("bell")}),
        onlyFor(real("flow", "Drift", kGroupAnimation, 0.7, 0.0, 3.0, 0.05),
                "stringMode",
                {QStringLiteral("bell")}),

        notWhile(real("glowWidthPx", "Glow width", kGroupColors, 14.0, 2.0, 60.0, 1.0, "px"), "glow",
                 {QStringLiteral("0")}),
        choice("colorMode", "Colours", kGroupColors, "white", stringColours()),

        // The far end of a gradient, and the two switches that apply to
        // any of the modes.
        color("colorTo", "Second colour", kGroupColors, "#b7a4ff"),
        // Each string a little way round the wheel from the next: nothing
        // to turn in white, and the palette gives each one its own already.
        notWhile(onlyFor(boolean("perString", "A colour each", kGroupColors, false),
                         "colorMode",
                         {QStringLiteral("single"), QStringLiteral("gradient"), QStringLiteral("album"),
                          QStringLiteral("wallpaper")}),
                 "count", {QStringLiteral("1")}),
        // White has no hue to turn, so the switch is offered only with a
        // colour.
        onlyFor(boolean("cycleColors", "Turn the colours", kGroupColors, false),
                "colorMode",
                {QStringLiteral("single"), QStringLiteral("palette"), QStringLiteral("gradient"),
                 QStringLiteral("album"), QStringLiteral("wallpaper")}),
    };

    appendCommon(layer);
    colouredByMode(layer);

    // Strings run across the screen, so where they are is only how high:
    // offered with their shape, centred to begin with, and never sideways
    // or tilted.
    for (PropertySpec& spec : layer.properties) {
        if (spec.key == QStringLiteral("y")) {
            spec.group = QString::fromUtf8(kGroupShape);
            spec.label = QStringLiteral("Height on screen");
            spec.minimum = 0.05;
            spec.maximum = 0.95;
        } else if (spec.key == QStringLiteral("x") || spec.key == QStringLiteral("rotation")) {
            spec = shownAs(spec, "canvas");
        }
    }
    return layer;
}

// A property every element has, starting somewhere else on this one. A
// record is black vinyl whatever colour a shape starts as.
void startsAt(LayerSchema& layer, const char* key, const QVariant& value) {
    for (PropertySpec& spec : layer.properties) {
        if (spec.key == QString::fromUtf8(key)) {
            spec.defaultValue = value;
            return;
        }
    }
}

// The ways a row of bars can be drawn.
[[nodiscard]] QStringList barStyles() {
    return {QStringLiteral("soft"),
            QStringLiteral("pixel"),
            QStringLiteral("line"),
            QStringLiteral("dots")};
}

// How a row of the spectrum looks: four drawn as light, one as coloured
// glass, and the plain bars, whose shape the bar style then says.
[[nodiscard]] QStringList spectrumLooks() {
    return {QStringLiteral("neon"),
            QStringLiteral("led"),
            QStringLiteral("wave"),
            QStringLiteral("curtain"),
            QStringLiteral("glass"),
            QStringLiteral("bars")};
}

// How the orb is drawn, each a shader of its own: smoked glass with light
// folded up inside, a soap bubble, liquid metal, and a ball wound of threads.
[[nodiscard]] QStringList orbLooks() {
    return {QStringLiteral("glass"),
            QStringLiteral("bubble"),
            QStringLiteral("metal"),
            QStringLiteral("threads")};
}

// Where a row of bars takes its colours from.
[[nodiscard]] QStringList barColours() {
    return {QStringLiteral("white"),
            QStringLiteral("single"),
            QStringLiteral("gradient"),
            QStringLiteral("wallpaper"),
            QStringLiteral("album")};
}

// A row of bars along the bottom of the screen, following the spectrum.
//
// One element rather than one per bar: they are a row, they move together,
// and how many of them there are is a setting like any other.
[[nodiscard]] LayerSchema spectrumLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kSpectrumType);
    layer.label = QStringLiteral("Spectrum");
    layer.properties = {
        // How it is drawn, first of everything and as pictures: the one
        // choice that changes what the row is.
        shownAs(choice("look", "Look", kGroupShape, "neon", spectrumLooks()),
                "pictures:spectrum-looks"),

        integer("bars", "How many", kGroupShape, 96, 16, 256),

        // Of the screen's height, and of its width: a row that filled the
        // screen would be a wall rather than something along the bottom.
        real("height", "Height", kGroupShape, 0.1, 0.01, 0.6, 0.005),
        real("sideMargin", "Side margin", kGroupShape, 0.0, 0.0, 0.45, 0.005),

        // How much of the room between one bar and the next is the gap
        // beside it. The bars themselves are whatever is left over, so
        // more bars means thinner bars rather than a shorter row.
        // The wave and the curtain have no bars to part.
        notWhile(real("gapRatio", "Gap", kGroupShape, 0.3, 0.0, 0.8, 0.01), "look",
                 {QStringLiteral("wave"), QStringLiteral("curtain")}),

        onlyFor(choice("barStyle", "Bars", kGroupShape, "soft", barStyles()), "look",
                {QStringLiteral("bars")}),
        // A mark held over each bar's last height belongs to the bars drawn
        // as light; over the plain ones it reads as a stray line, and the
        // wave and the curtain have no bar to hold one over.
        onlyFor(boolean("peaks", "Peak marks", kGroupShape, false), "look",
                {QStringLiteral("neon"), QStringLiteral("led")}),
        boolean("mirrored", "Bass in the middle", kGroupShape, false),

        // What it does with what it hears.
        integer("riseMs", "Rise", kGroupAnimation, 60, 0, 600, 10, "ms"),
        integer("fallMs", "Fall", kGroupAnimation, 320, 40, 3000, 10, "ms"),

        // How much each bar is pulled towards the ones beside it, which is
        // what keeps a silent band from standing perfectly still.
        real("smoothness", "Smoothness", kGroupAnimation, 0.5, 0.0, 1.0, 0.05),

        choice("colorMode", "Colours", kGroupColors, "gradient", barColours()),
        color("colorTo", "Second colour", kGroupColors, "#ff5cc8"),
        // Lamps on a board, a hanging curtain and glass throw none.
        notWhile(real("reflection", "Reflection", kGroupColors, 0.35, 0.0, 1.0), "look",
                 {QStringLiteral("led"), QStringLiteral("curtain"), QStringLiteral("glass")}),

        // The whole row turning slowly through the wheel, for somebody who
        // wants that. Minutes a turn rather than seconds: this is a
        // wallpaper, not a light show.
        boolean("cycleColors", "Turn the colours", kGroupColors, false),
    };

    appendCommon(layer);
    colouredByMode(layer);
    withoutCommon(layer, {"rotation", "blendMode"});

    // Along the bottom of the screen, above whatever the desktop keeps
    // there, and softer than everything else by default: a row of bars is
    // something to catch the eye rather than something to hold it.
    startsAt(layer, "color", QStringLiteral("#4cc9ff"));
    startsAt(layer, "opacity", 0.85);
    startsAt(layer, "y", 1.0);
    startsAt(layer, "glow", 0.55);

    return layer;
}

// The spectrum as a small desktop device: knobs for bass, mid and treble,
// and a board of lamps lit by the bars. Placed and sized as the record is,
// by its middle and its height, and dragged about the preview the same way.
[[nodiscard]] LayerSchema spectrumDeviceLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kSpectrumDeviceType);
    layer.label = QStringLiteral("Spectrum device");
    layer.properties = {
        // How tall it is, of the screen's height; it is 2.8 times that across.
        real("size", "Size", kGroupShape, 0.2, 0.06, 0.6, 0.005),

        // Columns of lamps on its board.
        integer("bars", "Columns", kGroupShape, 32, 12, 48),
        boolean("peaks", "Peak lamps", kGroupShape, true),
        boolean("mirrored", "Bass in the middle", kGroupShape, false),

        integer("riseMs", "Rise", kGroupAnimation, 50, 0, 600, 10, "ms"),
        integer("fallMs", "Fall", kGroupAnimation, 280, 40, 3000, 10, "ms"),
        real("smoothness", "Smoothness", kGroupAnimation, 0.1, 0.0, 1.0, 0.05),

        // The lamps run from the colour at the floor to this at the top.
        color("colorTo", "Top colour", kGroupColors, "#c06bff"),
    };

    appendCommon(layer);
    withoutCommon(layer, {"glow", "blendMode"});

    startsAt(layer, "color", QStringLiteral("#ffd23f"));
    startsAt(layer, "opacity", 1.0);
    startsAt(layer, "x", 0.78);
    startsAt(layer, "y", 0.8);

    return layer;
}

// A record on a turntable, turning while something is playing.
//
// One element rather than a disc, a label and a needle: they are one thing,
// they are moved together and the size of them is a setting like any other.
[[nodiscard]] QStringList slideSides() {
    return {QStringLiteral("right"), QStringLiteral("left")};
}

[[nodiscard]] LayerSchema recordLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kRecordType);
    layer.label = QStringLiteral("Record");
    layer.properties = {
        // Across the screen's height, which is what keeps a record the same
        // size on any monitor.
        real("size", "Size", kGroupShape, 0.42, 0.05, 1.2, 0.005),

        // Slower than a real turntable on purpose: this is something to
        // have on a desktop all day, not something to watch.
        real("turnsPerMinute", "Spin speed", kGroupAnimation, 24.0, 2.0, 100.0, 0.5),

        // How far the record is pulled out of its sleeve, as a share of how
        // wide the sleeve is. None of it is a record put away; all of it is
        // a record beside its sleeve.
        real("slideOut", "Slide out", kGroupShape, 0.55, 0.0, 1.0, 0.01),

        // And which way it comes out.
        choice("slideSide", "Slides to", kGroupShape, "right", slideSides()),

        // How much of a shadow the sleeve and the record throw. None of it
        // is a flat composition, which is a choice somebody may want.
        real("shadow", "Shadow", kGroupShape, 0.5, 0.0, 1.0, 0.05),

        // The album art again, far too blurred to make out and darkened,
        // behind the whole thing. Worked out once a track rather than once
        // a frame.
        boolean("backdrop", "Album backdrop", kGroupColors, true),

        // The card the record came in, for when there is no album art to
        // put on it.
        color("sleeveColor", "Sleeve", kGroupColors, "#2b2b33"),

        // The paper in the middle, when there is no album art to put there.
        color("labelColor", "Label", kGroupColors, "#b9a07c"),

        boolean("showTonearm", "Tonearm", kGroupShape, false),
    };

    appendCommon(layer);
    withoutCommon(layer, {"glow", "blendMode", "rotation"});

    // Vinyl, and all of it: a record you can see the wallpaper through is
    // not a record.
    startsAt(layer, "color", QStringLiteral("#131318"));
    startsAt(layer, "opacity", 1.0);

    return layer;
}

[[nodiscard]] QStringList ringQualities() {
    return {nameOfRingQuality(RingQuality::Low),
            nameOfRingQuality(RingQuality::Medium),
            nameOfRingQuality(RingQuality::High)};
}

[[nodiscard]] LayerSchema particlesLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kParticlesType);
    layer.label = QStringLiteral("Particle ring");
    layer.properties = {
        // How far out the ring sits and how wide the band of smoke around
        // it is, both across the screen's height.
        real("radius", "Size", kGroupShape, 0.26, 0.05, 0.6, 0.005),
        real("band", "Thickness", kGroupShape, 0.08, 0.01, 0.3, 0.005),

        // How many particles. Three steps rather than a number, because
        // the difference between four thousand and five is nothing anybody
        // can see and the difference between four and forty is what a
        // machine can carry.
        choice("quality", "Particles", kGroupShape, "medium", ringQualities()),

        // How big one of them is drawn, and how much light it carries.
        // Small, because thousands of them are added together.
        real("grainPx", "Grain", kGroupShape, 4.2, 1.0, 12.0, 0.1, "px"),
        real("brightness", "Brightness", kGroupColors, 0.075, 0.01, 0.4, 0.005),

        // How far the smoke wanders from the ring, and how fast that
        // wandering travels.
        real("wander", "Drift", kGroupAnimation, 0.55, 0.0, 1.5, 0.05),
        real("swirl", "Swirl", kGroupAnimation, 0.5, 0.0, 2.0, 0.05),

        // And how much a beat pushes the whole ring out.
        real("beat", "Answers the beat", kGroupAnimation, 0.5, 0.0, 1.0, 0.05),

        // The same ways of colouring it the strings have, less the one that
        // gives every string its own: a ring has no strings to give.
        choice("colorMode", "Colours", kGroupColors, "white", ringColours()),
        color("colorTo", "Second colour", kGroupColors, "#b7a4ff"),
        boolean("cycleColors", "Turn the colours", kGroupColors, false),
    };

    appendCommon(layer);
    colouredByMode(layer);
    withoutCommon(layer, {"glow", "blendMode"});

    // Smoke is light, so it starts where light starts rather than where a
    // shape does.
    startsAt(layer, "color", QStringLiteral("#ffffff"));
    startsAt(layer, "opacity", 0.9);

    return layer;
}

[[nodiscard]] QStringList inkQualities() {
    return {nameOfInkQuality(InkQuality::Low),
            nameOfInkQuality(InkQuality::Medium),
            nameOfInkQuality(InkQuality::High)};
}

[[nodiscard]] QStringList inkPapers() {
    return {nameOfInkPaper(InkPaper::Wallpaper),
            nameOfInkPaper(InkPaper::Paper),
            nameOfInkPaper(InkPaper::Light),
            nameOfInkPaper(InkPaper::Dark)};
}

[[nodiscard]] QStringList inkLooks() {
    return {nameOfInkLook(InkLook::Drop), nameOfInkLook(InkLook::Filaments)};
}

[[nodiscard]] QStringList inkShapes() {
    return {nameOfInkShape(InkShape::Heart), nameOfInkShape(InkShape::Dot)};
}

[[nodiscard]] LayerSchema inkLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kInkType);
    layer.label = QStringLiteral("Ink");
    layer.properties = {
        // How much of the screen the sheet covers.
        real("width", "Width", kGroupShape, 1.0, 0.1, 1.0, 0.01),
        real("height", "Height", kGroupShape, 1.0, 0.1, 1.0, 0.01),

        // How many filaments. Three steps rather than a number: the
        // difference between eight thousand and nine is nothing anybody
        // can see.
        choice("quality", "Filaments", kGroupShape, "high", inkQualities()),

        // Always the hair-thin filaments now, resting on two winding
        // strands when the music stops. The drop and the heart are not
        // offered: the heart is a layer of its own, and the drop was a
        // second theme hiding inside this one. Kept, and kept out of the
        // form, so a style that names them still reads.
        shownAs(choice("look", "Look", kGroupShape, "filaments", inkLooks()), "canvas"),
        shownAs(choice("restShape", "Shape", kGroupShape, "dot", inkShapes()), "canvas"),

        // How much ink a strand lays down as it goes. It is a line now and
        // not a dab: the old number was what one of tens of thousands of
        // dabs contributed, where a strand is one line drawn once and has
        // to carry the lot.
        real("strength", "Density", kGroupColors, 0.5, 0.01, 1.0, 0.01),

        // What the music does to it.
        real("burst", "Beat burst", kGroupAnimation, 0.9, 0.0, 1.0, 0.05),
        real("turbulence", "Turbulence", kGroupAnimation, 0.9, 0.0, 2.5, 0.05),

        // Where the core sits, and how far it is allowed off that. Nothing
        // by default: a core that slides about for no reason anybody can
        // hear is one the eye keeps having to find again.
        real("coreX", "Core across", kGroupAnimation, 0.0, -0.45, 0.45, 0.01),
        real("coreY", "Core down", kGroupAnimation, 0.0, -0.45, 0.45, 0.01),
        real("coreDrift", "Core drift", kGroupAnimation, 0.0, 0.0, 2.0, 0.05),

        // Ink that is light where the wallpaper under it is dark and dark
        // where it is light; dark ink on a sheet of paper of its own; light
        // strands added to the wallpaper; or dark ones laid over it. Only
        // the paper hides the wallpaper.
        choice("paperMode", "Ground", kGroupColors, "auto", inkPapers()),

        choice("colorMode", "Colours", kGroupColors, "single", inkColours()),
        color("colorTo", "Second colour", kGroupColors, "#7a6cff"),
        boolean("cycleColors", "Turn the colours", kGroupColors, false),

        // The faint strands can be softened a little so they sit behind the
        // sharp ones. Nothing by default: the whole point of the strands is
        // that they are hair thin and clean, and a blur undoes that.
        real("depth", "Depth blur", kGroupColors, 0.0, 0.0, 1.0, 0.05),

        // The numbers behind the flow. They have good values and most
        // people will never open this, but what a flow looks like is the
        // balance between them and that is a thing to be felt rather than
        // argued about, so they are all here with the preview running.
        real("life", "Filament life", kGroupAdvanced, 13.0, 0.5, 48.0, 0.5),
        real("flowSpeed", "Flow speed", kGroupAdvanced, 2.6, 0.2, 16.0, 0.1),
        real("trailLength", "Strand length", kGroupAdvanced, 64.0, 8.0, 64.0, 1.0),
        real("lineWidth", "Line width", kGroupAdvanced, 0.0011, 0.0003, 0.006, 0.0001),
        real("taper", "Tail taper", kGroupAdvanced, 0.85, 0.0, 1.0, 0.05),
        real("coreGlow", "Core falloff", kGroupAdvanced, 1.5, 0.0, 6.0, 0.1),
        real("emission", "Bundles in use", kGroupAdvanced, 0.5, 0.05, 1.0, 0.01),
        real("coherence", "Bundle coherence", kGroupAdvanced, 0.98, 0.0, 1.0, 0.02),
        real("noiseScale", "Noise scale", kGroupAdvanced, 4.5, 0.5, 24.0, 0.5),

        // How eager the two judgements the sound is put through are. They
        // belong to the shared listening rather than to the ink, and they
        // are here because the ink is the only thing using it so far.
        real("buildUpSensitivity", "Build-up sensitivity", kGroupAdvanced, 1.0, 0.2, 5.0, 0.1),
        real("dropSensitivity", "Drop sensitivity", kGroupAdvanced, 1.0, 0.2, 5.0, 0.1),

        // Off. It is a ruler, not a decoration: it draws the beats it
        // heard and the three band levels over the top so a delay between
        // one and the other can be seen rather than argued about.
        // A drop lights a few of the filaments already out on the paper
        // and they throw bundles of their own from where they are, which
        // is what keeps a big moment from being one thing happening in
        // one place.
        boolean("secondaryBursts", "Secondary bursts", kGroupAdvanced, true),
        notWhile(real("secondaryCount", "Bursts per drop", kGroupAdvanced, 4.0, 1.0, 12.0, 1.0),
                 "secondaryBursts", {QStringLiteral("false")}),
        notWhile(real("secondaryStrength", "Burst strength", kGroupAdvanced, 0.6, 0.1, 1.0, 0.05),
                 "secondaryBursts", {QStringLiteral("false")}),
        notWhile(real("secondaryFrom", "Drop needed for one", kGroupAdvanced, 0.45, 0.1, 1.0, 0.05),
                 "secondaryBursts", {QStringLiteral("false")}),

        boolean("debugOverlay", "Show the beat meter", kGroupAdvanced, false),
    };

    appendCommon(layer);
    colouredByMode(layer);

    // Ink that reads the wallpaper is given its colour by it, whatever has
    // been chosen.
    for (PropertySpec& spec : layer.properties) {
        for (const char* key : {"colorMode", "color", "colorTo", "cycleColors", "hueShift"}) {
            if (spec.key == QString::fromLatin1(key)) {
                spec = notWhile(spec, "paperMode", {QStringLiteral("auto")});
            }
        }
    }
    withoutCommon(layer, {"glow", "blendMode"});

    // Ink is ink: it starts black, and the sheet it is on is most of the
    // picture rather than something laid faintly over the wallpaper.
    startsAt(layer, "color", QStringLiteral("#101014"));
    startsAt(layer, "opacity", 1.0);

    return layer;
}

[[nodiscard]] QStringList lightPalettes() {
    return {nameOfLightPalette(LightPalette::Auto),
            nameOfLightPalette(LightPalette::Cool),
            nameOfLightPalette(LightPalette::Warm),
            nameOfLightPalette(LightPalette::Mono)};
}

// A concert rig seen through haze, over the whole desktop.
//
// Everything here is about keeping it a desktop: the lights are added over
// the wallpaper rather than painted on it, so where nothing is lit nothing
// changes, and the cap on how bright any of it gets is a setting of its own
// so that the icons stay readable under a chorus.
[[nodiscard]] LayerSchema lightsLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kLightsType);
    layer.label = QStringLiteral("Concert lights");
    layer.properties = {
        // How many moving heads, and how wide each shaft of light is, in
        // radians either side of where it is aimed. Narrow by default: a
        // beam is a beam because it is narrow, and a wide one is a wash.
        integer("beams", "Moving heads", kGroupShape, 4, 1, ConcertLights::kMostBeams),
        real("beamWidth", "Beam width", kGroupShape, 0.09, 0.02, 0.25, 0.005),

        // How much smoke the beams are seen through. None of it is beams
        // that are plain gradients; all of it is a room you could not see
        // across.
        real("haze", "Haze", kGroupShape, 0.6, 0.0, 1.0, 0.05),

        // A soft pool of light behind the words. It goes where the words
        // are; where nothing says where that is, it goes where the
        // position says.
        boolean("followSpot", "Follow-spot on the words", kGroupShape, true),

        // How fast the heads sweep when nothing in particular is
        // happening. The music speeds them up on its own.
        real("sweepSpeed", "Sweep speed", kGroupAnimation, 1.0, 0.0, 3.0, 0.05),

        // The blinder on a drop. On but gentle by default, never more than
        // three times a second whatever this says, and never as bright as
        // white: the engine holds a ceiling of its own under this.
        boolean("flashes", "Flash on drops", kGroupAnimation, true),
        onlyFor(real("flashStrength", "Flash strength", kGroupAnimation, 0.45, 0.0, 1.0, 0.05),
                "flashes",
                {QStringLiteral("true")}),

        // Where the colours come from: the song's own character, or a
        // palette somebody chose, or one colour of their own.
        choice("palette", "Palette", kGroupColors, "auto", lightPalettes()),

        // How much of the coloured glow from below there is.
        real("wash", "Wash", kGroupColors, 0.5, 0.0, 1.0, 0.05),

        // The brightest anything here may make a pixel, however much light
        // piles up on it. Modest by default: this is behind the icons.
        real("brightnessCap", "Brightness cap", kGroupColors, 0.55, 0.1, 1.0, 0.05),
    };

    appendCommon(layer);
    withoutCommon(layer, {"glow", "blendMode", "rotation"});

    // The colour is the one colour of the mono palette, and means nothing
    // to the others. Where the spot goes when nothing says where the words
    // are is the position every element has.
    for (PropertySpec& spec : layer.properties) {
        if (spec.key == QStringLiteral("color")) {
            spec = onlyFor(spec, "palette", {nameOfLightPalette(LightPalette::Mono)});
        }
    }

    startsAt(layer, "color", QStringLiteral("#8fb8ff"));
    startsAt(layer, "opacity", 0.85);
    startsAt(layer, "y", 0.78);

    return layer;
}

// A heart drawn in pixels, beating with the music and giving off pixels.
//
// Its own colour is the body; the outline, the shadow and the highlight
// are worked out from it, so one colour is all anybody has to choose.
[[nodiscard]] LayerSchema shadertoyLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kShadertoyType);
    layer.label = QStringLiteral("Shadertoy");
    layer.properties = {
        // Which shader: one that comes with the application, as
        // builtin:name, or a file with a mainImage in it. A file named
        // without a folder is looked for beside the user's own themes.
        ifShaderHas(text("shader", "Shader", kGroupShape, "builtin:spectrum"), "custom"),

        // For the orb: which of its looks, shown as pictures. Each is a
        // shader of its own, builtin:orb_<look>, which then stands in for
        // the shader above.
        ifShaderHas(shownAs(choice("look", "Look", kGroupShape, "glass", orbLooks()),
                            "pictures:orb-looks"),
                    "orb"),

        // A pass drawn first, into a picture of its own that the shader
        // above reads as iChannel0, as Shadertoy's Buffer A. Empty: none.
        // With one, the resolution below is Buffer A's, and the shader
        // above is drawn at the screen's: the heavy work small, the light
        // work over it -- a blur, say -- sharp.
        ifShaderHas(text("bufferA", "Buffer A", kGroupShape, ""), "custom"),

        // Particles kept in Buffer A instead of a picture, this many across
        // it and as many down, each drawn as a point of light; nought for
        // none. See ShadertoyItem.
        ifShaderHas(integer("particles", "Particles", kGroupAdvanced, 0, 0, 2048, 64), "custom"),

        // Which of the settings below the shader answers, with commas:
        // speed, colour, glow, cover, seeThrough; place, for one that
        // draws itself where its place and size say over a screen it
        // fills; across, for one that does the same but runs the whole
        // way across, so only its height and how far down it is are asked
        // for; dots, for one whose particles are drawn as round dots;
        // strands, for one whose particles are strung into lines, 320 to
        // each; wallpaper, for one that reads the wallpaper behind it as
        // iChannel2;
        // coverColours, for one with colours of its own that can take the
        // cover's instead;
        // box, for one drawn in a square of its own that can be
        // put anywhere and sized; and custom, for a shader of the user's own, which is
        // offered everything a shader can be given. Not a setting itself
        // -- it is said by whoever wrote the theme -- so in no group the
        // editor shows; the rest come and go with it, so a theme offers
        // its own settings and nothing that would do nothing.
        text("features", "Features", "", "custom,speed"),

        // How fast its clock runs against the song's.
        ifShaderHas(real("speed", "Speed", kGroupAnimation, 1.0, 0.0, 4.0, 0.05), "speed"),

        // How much of the screen's resolution it is drawn at. A shader
        // pays for every pixel it draws, so half across and half down is a
        // quarter of the work; the picture is stretched back up smoothly,
        // which a soft shader hardly shows.
        ifShaderHas(real("renderScale", "Resolution", kGroupAdvanced, 1.0, 0.25, 1.0, 0.05), "custom"),

        // How many new pictures a second at most; nought draws one every
        // frame the screen does. Between them the last is shown again,
        // which costs nothing.
        ifShaderHas(integer("fps", "Frames a second", kGroupAdvanced, 0, 0, 144, 1), "custom"),

        // Over the whole screen, or in a square of its own: one shape --
        // a sphere, a flower -- put where the place rows above say and as
        // big as this, a share of the screen's height.
        ifShaderHas(boolean("fillScreen", "Whole screen", kGroupPosition, true), "custom"),
        placedBy(ifShaderHas(onlyFor(real("size", "Size", kGroupPosition, 0.6, 0.05, 1.5, 0.01), "fillScreen",
                            {"false"}),
                    "custom|place|box|across")),
        placedBy(ifShaderHas(onlyFor(real("x", "Across", kGroupPosition, 0.5, -0.5, 1.5, 0.002), "fillScreen",
                            {"false"}),
                    "custom|place|box")),
        placedBy(ifShaderHas(onlyFor(real("y", "Down", kGroupPosition, 0.5, -0.5, 1.5, 0.002), "fillScreen",
                            {"false"}),
                    "custom|place|box|across")),
        ifShaderHas(onlyFor(real("rotation", "Rotation", kGroupPosition, 0.0, -180.0, 180.0, 1.0),
                            "fillScreen", {"false"}),
                    "custom"),

        // The song's cover, for a shader that shows it: off, and it is
        // drawn as if there were none.
        ifShaderHas(boolean("showCover", "Album cover", kGroupShape, true), "cover"),

        // A colour for a shader that takes one; white leaves it to the
        // shader, which usually takes the cover's. And a glow, for one
        // that draws one.
        // One with colours of its own keeps to them until told otherwise.
        ifShaderHas(color("color", "Colour", kGroupColors, "#ffffff"), "colour"),
        ifShaderHas(boolean("coverColours", "Colours of the cover", kGroupColors, false), "coverColours"),
        ifShaderHas(real("hueShift", "Hue shift", kGroupColors, 0.0, 0.0, 1.0, 0.005), "colour"),
        ifShaderHas(real("glow", "Glow", kGroupColors, 0.35, 0.0, 1.0), "glow"),

        real("opacity", "Opacity", kGroupColors, 0.9, 0.0, 1.0),

        // A shader's picture is laid over what is under it, or added to it
        // as light. It cannot be screened or multiplied.
        ifShaderHas(choice("blendMode", "Blending", kGroupColors, "normal", {"normal", "add"}), "custom"),

        // The shader's own alpha as how much of each pixel it covers, so
        // what it leaves out shows the wallpaper. Only for a shader written
        // to say so: Shadertoy itself ignores alpha.
        ifShaderHas(boolean("seeThrough", "See-through", kGroupColors, false), "seeThrough"),
    };

    return layer;
}

[[nodiscard]] LayerSchema bloomLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kBloomType);
    layer.label = QStringLiteral("Bloom");

    // A pass over the whole scene, so none of the common rows: it has no
    // place, no colour and no opacity of its own.
    layer.properties = {
        // How much of the glow is added back, and from how bright a light
        // starts to glow at all. Low lets the words and every grey glow;
        // high keeps it to what really burns.
        real("intensity", "Strength", kGroupColors, 0.6, 0.0, 2.0, 0.05),
        real("threshold", "Glows from", kGroupColors, 0.6, 0.0, 1.0, 0.01),

        // How far the glow reaches, as a multiple of its own size.
        real("radius", "Reach", kGroupShape, 1.0, 0.25, 3.0, 0.05),
    };
    return layer;
}

[[nodiscard]] LayerSchema pixelHeartLayer() {
    LayerSchema layer;
    layer.type = QString::fromUtf8(kPixelHeartType);
    layer.label = QStringLiteral("Pixel heart");
    layer.properties = {
        // How tall the heart is, as a share of the screen's height, and how
        // many pixels across it is drawn in.
        real("size", "Size", kGroupShape, 0.3, 0.05, 0.9, 0.01),
        integer("cells", "Pixels across", kGroupShape, 19, PixelHeart::kFewestCells,
                PixelHeart::kMostCells),

        // How hard the beat shakes the heart's own pixels, and how many
        // fly off it.
        real("kick", "Beat shake", kGroupAnimation, 0.6, 0.0, 1.0, 0.05),
        real("sparks", "Flying pixels", kGroupAnimation, 0.6, 0.0, 1.0, 0.05),
        boolean("fill", "Fills with the music", kGroupAnimation, false),

        choice("colorMode", "Colours", kGroupColors, "single", heartColours()),
    };

    appendCommon(layer);
    colouredByMode(layer);
    withoutCommon(layer, {"rotation", "blendMode"});

    // The glow every element has is a soft light behind it, in its own
    // colour.
    startsAt(layer, "color", QStringLiteral("#ffffff"));
    startsAt(layer, "glow", 0.35);
    startsAt(layer, "y", 0.42);

    return layer;
}

// Gathers what says where a thing in the scene is and how big and solid it
// is into one tab, Place: whether it fills the screen, across, down, its
// size, its turn and how solid it is -- each only where it means anything,
// so a theme that covers the whole screen offers how solid it is and no
// more. Things that sit somewhere on the screen get an anchor as well. They were spread over Position, Shape and Colours before, and the
// position tab was not offered for the scene at all, so a thing could only
// be moved by dragging it.
[[nodiscard]] LayerSchema placed(LayerSchema layer, std::initializer_list<const char*> sizes,
                                 bool movable = false) {
    // Whether it covers the screen comes first, since it decides whether
    // the rest are offered at all.
    QStringList moved = {QStringLiteral("fillScreen"), QStringLiteral("x"), QStringLiteral("y")};
    for (const char* size : sizes) {
        moved.append(QString::fromUtf8(size));
    }
    moved.append(QStringLiteral("rotation"));
    moved.append(QStringLiteral("opacity"));

    QList<PropertySpec> place;
    QList<PropertySpec> rest;
    for (const PropertySpec& spec : layer.properties) {
        (moved.contains(spec.key) ? place : rest).append(spec);
    }
    std::stable_sort(place.begin(), place.end(), [&moved](const PropertySpec& a, const PropertySpec& b) {
        return moved.indexOf(a.key) < moved.indexOf(b.key);
    });
    for (PropertySpec& spec : place) {
        spec.group = QString::fromUtf8(kGroupPlace);
        spec.section.clear();
    }
    if (place.isEmpty()) {
        return layer;
    }

    // A thing that sits somewhere on the screen can be put at one of nine
    // places at once: choosing one sets across and down, and it can be
    // dragged on from there. Offered wherever across is, and only there,
    // so a shader that covers the screen has none.
    if (movable) {
        for (qsizetype at = 0; at < place.size(); ++at) {
            const PropertySpec spec = place.at(at);
            if (spec.key != QStringLiteral("x")) {
                continue;
            }
            PropertySpec anchor =
                shownAs(choice("anchor", "Anchor", kGroupPlace, "center", anchors()), "anchorGrid");
            anchor.dependsOnKey = spec.dependsOnKey;
            anchor.dependsOnValues = spec.dependsOnValues;
            anchor.alsoDependsOnKey = spec.alsoDependsOnKey;
            anchor.alsoDependsOnValues = spec.alsoDependsOnValues;
            anchor.needsFeature = spec.needsFeature;
            anchor.enoughFeature = spec.enoughFeature;
            place.insert(at, anchor);
            break;
        }
    }

    // Where it is among the words and their card: behind both, between them,
    // or in front of everything.
    place.append(choice("stacking", "Front or back", kGroupPlace, "back",
                        {QStringLiteral("back"), QStringLiteral("middle"), QStringLiteral("front")}));

    layer.properties = place + rest;
    return layer;
}

[[nodiscard]] StyleSchema buildSchema() {
    StyleSchema schema;

    schema.addGroup({QString::fromUtf8(kGroupLyricStyle), QStringLiteral("Lyric style")});
    schema.addGroup({QString::fromUtf8(kGroupCards), QStringLiteral("Cards")});
    schema.addGroup({QString::fromUtf8(kGroupPosition), QStringLiteral("Position")});
    schema.addGroup({QString::fromUtf8(kGroupPlace), QStringLiteral("Place")});
    schema.addGroup({QString::fromUtf8(kGroupShape), QStringLiteral("Shape")});
    schema.addGroup({QString::fromUtf8(kGroupText), QStringLiteral("Text")});
    schema.addGroup({QString::fromUtf8(kGroupColors), QStringLiteral("Colours")});
    schema.addGroup({QString::fromUtf8(kGroupAnimation), QStringLiteral("Animation")});
    schema.addGroup({QString::fromUtf8(kGroupLayout), QStringLiteral("Layout")});
    schema.addGroup({QString::fromUtf8(kGroupAdvanced), QStringLiteral("Advanced")});

    // Bottom first, which is also the order the view draws them in.
    schema.addLayer(backgroundLayer());
    schema.addLayer(lyricsLayer());

    // The kinds a scene can be built out of. None of them is in a scene
    // until somebody adds one.
    schema.addLayer(placed(circleLayer(), {"radius"}, true));
    schema.addLayer(placed(ringLayer(), {"radius"}, true));
    schema.addLayer(placed(rectangleLayer(), {"width", "height"}, true));
    schema.addLayer(placed(pathLayer(), {}));
    schema.addLayer(placed(imageLayer(), {"width", "height"}, true));
    schema.addLayer(placed(stringsLayer(), {"width"}));
    schema.addLayer(placed(recordLayer(), {"size"}, true));
    schema.addLayer(placed(spectrumLayer(), {"height"}));
    schema.addLayer(placed(spectrumDeviceLayer(), {"size"}, true));
    schema.addLayer(placed(particlesLayer(), {"radius"}, true));
    schema.addLayer(placed(inkLayer(), {"width", "height"}));
    schema.addLayer(placed(lightsLayer(), {}));
    schema.addLayer(placed(pixelHeartLayer(), {"size"}, true));
    schema.addLayer(placed(shadertoyLayer(), {"size"}, true));
    schema.addLayer(bloomLayer());

    return schema;
}

}  // namespace

QString lyricStyleLabel(const QString& id) {
    static const QHash<QString, QString> names = {
        {QStringLiteral("none"), QStringLiteral("No lyrics")},
        {QStringLiteral("list"), QStringLiteral("List")},
        {QStringLiteral("karaoke"), QStringLiteral("Karaoke")},
        {QStringLiteral("typewriter"), QStringLiteral("Typewriter")},
        {QStringLiteral("single"), QStringLiteral("Single line")},
        {QStringLiteral("pop"), QStringLiteral("Word pop")},
        {QStringLiteral("composition"), QStringLiteral("Composition")},
        {QStringLiteral("fade"), QStringLiteral("Fade")},
        {QStringLiteral("depth"), QStringLiteral("Depth")},
        {QStringLiteral("spotlight"), QStringLiteral("Spotlight")},
        {QStringLiteral("subtitle"), QStringLiteral("Subtitles")},
        {QStringLiteral("twoline"), QStringLiteral("Two lines")},
        {QStringLiteral("focus"), QStringLiteral("Focus pull")},
        {QStringLiteral("stack"), QStringLiteral("Card stack")},
        {QStringLiteral("chat"), QStringLiteral("Chat")},
        {QStringLiteral("poster"), QStringLiteral("Poster")},
        {QStringLiteral("flap"), QStringLiteral("Split-flap")},
        {QStringLiteral("neon"), QStringLiteral("Neon")},
        {QStringLiteral("slab"), QStringLiteral("Slab")},
        {QStringLiteral("tower"), QStringLiteral("Word tower")},
        {QStringLiteral("keyword"), QStringLiteral("Keyword")},
        {QStringLiteral("cutout"), QStringLiteral("Cut-out")},
        {QStringLiteral("rail"), QStringLiteral("Side rail")},
        {QStringLiteral("wall"), QStringLiteral("Wall of words")},
        {QStringLiteral("swiss"), QStringLiteral("Swiss grid")},
        {QStringLiteral("credits"), QStringLiteral("Film credits")},
        {QStringLiteral("inverted"), QStringLiteral("Inverted")},
        {QStringLiteral("split"), QStringLiteral("Split")},
        {QStringLiteral("ransom"), QStringLiteral("Ransom note")},
        {QStringLiteral("ghost"), QStringLiteral("Outline next")},
        {QStringLiteral("redacted"), QStringLiteral("Redacted")},
        {QStringLiteral("highlighter"), QStringLiteral("Highlighter")},
        {QStringLiteral("echo"), QStringLiteral("Echo")},
    };

    return names.value(id, id);
}

QStringList demoCardStyles() {
    return {QStringLiteral("letter"), QStringLiteral("cd"),   QStringLiteral("note"),
            QStringLiteral("holo"),   QStringLiteral("hifi"), QStringLiteral("deck"),
            QStringLiteral("vu"),     QStringLiteral("pass"), QStringLiteral("setlist"),
            QStringLiteral("cassette"), QStringLiteral("receipt")};
}

QString cardStyleLabel(const QString& id) {
    static const QHash<QString, QString> names = {
        {QStringLiteral("none"), QStringLiteral("No card")},
        {QStringLiteral("glass"), QStringLiteral("Glass")},
        {QStringLiteral("vinyl"), QStringLiteral("Vinyl")},
        {QStringLiteral("polaroid"), QStringLiteral("Polaroid")},
        {QStringLiteral("letter"), QStringLiteral("Letter")},
        {QStringLiteral("minimal"), QStringLiteral("Minimal")},
        {QStringLiteral("cd"), QStringLiteral("CD")},
        {QStringLiteral("ticket"), QStringLiteral("Ticket")},
        {QStringLiteral("cinema"), QStringLiteral("Cinema")},
        {QStringLiteral("cyber"), QStringLiteral("Cyberpunk")},
        {QStringLiteral("note"), QStringLiteral("Sticky note")},
        {QStringLiteral("cassette"), QStringLiteral("Cassette")},
        {QStringLiteral("receipt"), QStringLiteral("Receipt")},
        {QStringLiteral("booklet"), QStringLiteral("Lyric booklet")},
        {QStringLiteral("aura"), QStringLiteral("Aura")},
        {QStringLiteral("gradient"), QStringLiteral("Gradient")},
        {QStringLiteral("led"), QStringLiteral("LED board")},
        {QStringLiteral("terminal"), QStringLiteral("Terminal")},
        {QStringLiteral("pocket"), QStringLiteral("Pocket player")},
        {QStringLiteral("holo"), QStringLiteral("Holo card")},
        {QStringLiteral("strip"), QStringLiteral("Photo booth")},
        {QStringLiteral("brutal"), QStringLiteral("Brutalist")},
        {QStringLiteral("hifi"), QStringLiteral("Hi-fi receiver")},
        {QStringLiteral("newspaper"), QStringLiteral("Newspaper")},
        {QStringLiteral("fold"), QStringLiteral("Folded newspaper")},
        {QStringLiteral("tape"), QStringLiteral("Tape")},
        {QStringLiteral("player"), QStringLiteral("Player")},
        {QStringLiteral("deck"), QStringLiteral("Hi-fi deck")},
        {QStringLiteral("setlist"), QStringLiteral("Setlist")},
        {QStringLiteral("capsule"), QStringLiteral("Capsule")},
        {QStringLiteral("festival"), QStringLiteral("Festival poster")},
        {QStringLiteral("pass"), QStringLiteral("Backstage pass")},
        {QStringLiteral("swiss"), QStringLiteral("Swiss poster")},
        {QStringLiteral("float"), QStringLiteral("Floating")},
        {QStringLiteral("marquee"), QStringLiteral("Marquee")},
        {QStringLiteral("letterpress"), QStringLiteral("Letterpress")},
        {QStringLiteral("jukebox"), QStringLiteral("Jukebox")},
        {QStringLiteral("zine"), QStringLiteral("Zine")},
        {QStringLiteral("psych"), QStringLiteral("Psychedelic")},
        {QStringLiteral("palette"), QStringLiteral("Palette print")},
        {QStringLiteral("seven"), QStringLiteral("7-inch single")},
        {QStringLiteral("vu"), QStringLiteral("VU meter")},
        {QStringLiteral("sheet"), QStringLiteral("Sheet music")},
    };

    return names.value(id, id);
}

namespace {

// The layout the words are shown in, whether a card's or the style chosen
// for them on the wallpaper.
[[nodiscard]] QString wordsLayout(const QVariantMap& values) {
    const QString card = values.value(QStringLiteral("cardStyle")).toString();
    if (card.isEmpty() || card == QStringLiteral("none")) {
        return values.value(QStringLiteral("lyricStyle")).toString();
    }
    return layoutOfCard(card, values.value(QStringLiteral("cardCyberLook")).toString());
}

// What a property's condition is about: another property, or one of the
// three things worked out from several of them.
[[nodiscard]] QVariant heldFor(const QString& key, const QVariantMap& values) {
    if (key == QLatin1String(kWordsLayout)) {
        return wordsLayout(values);
    }
    if (key == QLatin1String(kWordsEdge)) {
        return values.value(QStringLiteral("lyricStyle")).toString() == QStringLiteral("stack")
                   ? QString{}
                   : values.value(QStringLiteral("textEffect")).toString();
    }
    if (key == QLatin1String(kCardDrawn)) {
        const QString card = values.value(QStringLiteral("cardStyle")).toString();
        return card == QStringLiteral("capsule") &&
                       values.value(QStringLiteral("cardCapsuleLook")).toString() == QStringLiteral("classic")
                   ? QStringLiteral("capsuleclassic")
                   : card;
    }
    return values.value(key);
}

}  // namespace

bool PropertySpec::appliesTo(const QVariantMap& values) const {
    if (!needsFeature.isEmpty()) {
        const QStringList features =
            values.value(QStringLiteral("features")).toString().split(QLatin1Char(','), Qt::SkipEmptyParts);
        bool has = false;
        for (const QString& feature : features) {
            for (const QString& wanted : needsFeature.split(QLatin1Char('|'))) {
                has = has || feature.trimmed() == wanted;
            }
        }
        if (!has) {
            return false;
        }
    }

    for (const auto& [other, idle] : idleWhile) {
        const QVariant held = heldFor(other, values);
        if (held.isValid() && idle.contains(held.toString())) {
            return false;
        }
    }

    if (dependsOnKey.isEmpty()) {
        return true;
    }

    if (!enoughFeature.isEmpty()) {
        const QStringList features =
            values.value(QStringLiteral("features")).toString().split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (const QString& feature : features) {
            if (enoughFeature.split(QLatin1Char('|')).contains(feature.trimmed())) {
                return true;
            }
        }
    }

    // A layer that says nothing about what this depends on is a layer the
    // condition cannot be met on.
    const QVariant held = heldFor(dependsOnKey, values);
    if (!held.isValid() || !dependsOnValues.contains(held.toString())) {
        return false;
    }
    if (alsoDependsOnKey.isEmpty()) {
        return true;
    }
    const QVariant also = values.value(alsoDependsOnKey);
    return also.isValid() && alsoDependsOnValues.contains(also.toString());
}

bool PropertySpec::isNumeric() const {
    return type == PropertyType::Int || type == PropertyType::Real;
}

QVariant PropertySpec::coerce(const QVariant& value) const {
    switch (type) {
    case PropertyType::Bool:
        // Only an actual boolean. Reading 1 or "yes" as true would mean a
        // document could set a switch by accident.
        if (value.typeId() != QMetaType::Bool) {
            return {};
        }
        return value.toBool();

    case PropertyType::Int:
    case PropertyType::Real: {
        if (value.typeId() != QMetaType::Int && value.typeId() != QMetaType::LongLong &&
            value.typeId() != QMetaType::Double && value.typeId() != QMetaType::Float) {
            return {};
        }

        const qreal held = std::clamp(value.toDouble(), minimum, maximum);
        if (type == PropertyType::Int) {
            return static_cast<int>(qRound(held));
        }
        return held;
    }

    case PropertyType::Color: {
        if (value.typeId() == QMetaType::QColor) {
            const QColor held = value.value<QColor>();
            return held.isValid() ? QVariant::fromValue(held) : QVariant{};
        }
        if (value.typeId() != QMetaType::QString) {
            return {};
        }

        // An unreadable colour is dropped rather than applied as black on
        // black.
        const QColor parsed = QColor::fromString(value.toString());
        return parsed.isValid() ? QVariant::fromValue(parsed) : QVariant{};
    }

    case PropertyType::Enum:
        if (value.typeId() != QMetaType::QString) {
            return {};
        }
        // A name nobody declared would leave the view with nothing to do, so
        // it is refused here rather than silently falling back later.
        return options.contains(value.toString()) ? value.toString() : QVariant{};

    case PropertyType::Text:
        if (value.typeId() != QMetaType::QString) {
            return {};
        }
        return value.toString();
    }

    return {};
}

QString PropertySpec::labelFor(const QVariantMap& values) const {
    if (!variantKey.isEmpty() && !variantLabel.isEmpty() &&
        variantValues.contains(values.value(variantKey).toString())) {
        return variantLabel;
    }
    return label;
}

QString PropertySpec::controlFor(const QVariantMap& values) const {
    if (!variantKey.isEmpty() && !variantControl.isEmpty() &&
        variantValues.contains(values.value(variantKey).toString())) {
        return variantControl;
    }
    return control;
}

const PropertySpec* LayerSchema::property(const QString& key) const {
    const auto found = std::find_if(properties.cbegin(),
                                    properties.cend(),
                                    [&key](const PropertySpec& spec) { return spec.key == key; });
    return found == properties.cend() ? nullptr : &*found;
}

QVariantMap LayerSchema::defaults() const {
    QVariantMap values;
    for (const PropertySpec& spec : properties) {
        values.insert(spec.key, spec.defaultValue);
    }
    return values;
}

const QList<LayerSchema>& StyleSchema::layers() const {
    return m_layers;
}

const LayerSchema* StyleSchema::layer(const QString& type) const {
    const auto found = std::find_if(m_layers.cbegin(),
                                    m_layers.cend(),
                                    [&type](const LayerSchema& each) { return each.type == type; });
    return found == m_layers.cend() ? nullptr : &*found;
}

const QList<GroupSpec>& StyleSchema::groups() const {
    return m_groups;
}

QString StyleSchema::groupLabel(const QString& id) const {
    const auto found = std::find_if(
        m_groups.cbegin(), m_groups.cend(), [&id](const GroupSpec& each) { return each.id == id; });
    return found == m_groups.cend() ? QString{} : found->label;
}

void StyleSchema::addLayer(LayerSchema layer) {
    m_layers.append(std::move(layer));
}

void StyleSchema::addGroup(GroupSpec group) {
    m_groups.append(std::move(group));
}

const StyleSchema& styleSchema() {
    static const StyleSchema schema = buildSchema();
    return schema;
}

}  // namespace lw::style
