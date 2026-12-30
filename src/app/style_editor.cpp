#include "app/style_editor.h"

#include "style/property_schema.h"

#include <QVariantMap>

#include <utility>

namespace lw::app {
namespace {

const QString kLyricStyle = QStringLiteral("lyricStyle");
const QString kCardStyle = QStringLiteral("cardStyle");
const QString kNone = QStringLiteral("none");

// The lyric style there is before one has been chosen.
const QString kFirstStyle = QStringLiteral("swell");

// How much of the screen's height the widest cards come in.
constexpr double kWideCardSize = 0.3;

// The room and the accent a lyric style is drawn for, where they are not what
// the words come with: a conversation is narrow and tall, a ring of words
// nearly as wide as the screen.
struct StyleRoom {
    const char* style;
    double width;
    int rowsBelow;
    const char* accent;
};

constexpr StyleRoom kStyleRooms[] = {
    {"messages", 0.46, 8, "#ff6b57"},  {"notices", 0.52, 5, "#ff6b57"},
    {"impact", 0.8, 5, "#ff6b57"},     {"sharpen", 0.75, 3, nullptr},
    {"mural", 0.75, 7, "#ff6b57"},     {"lens", 0.75, 6, "#ff6b57"},
    {"singalong", 0.75, 4, "#ffb84d"}, {"sketch", 0.75, 4, "#ff6b57"},
    {"glide", 0.85, 3, "#ffb84d"},     {"dust", 0.85, 7, nullptr},
    {"carousel", 0.85, 5, "#ff6b57"},  {"clothesline", 0.8, 6, "#ff6b57"},
    {"swell", 0.7, 6, "#ff6b57"},      {"hinge", 0.75, 6, "#ff6b57"},
    {"ripple", 0.75, 5, "#ff6b57"},    {"borrow", 0.75, 6, "#ffb84d"},
    {"telescope", 0.8, 7, "#ff6b57"},  {"drift", 0.8, 6, "#ff6b57"},
    {"ribbon", 0.9, 6, "#ffb84d"},     {"balance", 0.75, 6, "#ffb84d"},
    {"parting", 0.8, 6, "#ff6b57"},    {"dial", 0.85, 7, "#ff6b57"},
};

[[nodiscard]] QString lyricsId() {
    return QString::fromUtf8(style::kLyricsLayerId);
}

[[nodiscard]] QString wordsValue(const style::StyleDocument& document, const QString& key) {
    return document.value(lyricsId(), key).toString();
}

// What the words' settings are kept under: the card they are in, or the way
// they are shown without one.
[[nodiscard]] QString wordsKeyOf(const style::StyleDocument& document) {
    const QString card = wordsValue(document, kCardStyle);
    return card != kNone ? kCardStyle + QLatin1Char('/') + card
                         : kLyricStyle + QLatin1Char('/') + wordsValue(document, kLyricStyle);
}

[[nodiscard]] QString themeKeyOf(const style::StyleDocument& document) {
    return QStringLiteral("theme/") + document.name();
}

// The words and the ground behind them from one look, in another. Whether
// the words are on at all is not a setting of theirs, and stays.
void putWordsOf(const style::StyleDocument& from, style::StyleDocument& into) {
    for (const style::StyleLayer& layer : from.layers()) {
        if (layerInScope(layer.id, QStringLiteral("words"))) {
            const bool enabled = into.isLayerEnabled(layer.id);
            into.replaceLayer(layer);
            into.setLayerEnabled(layer.id, enabled);
        }
    }
}

// What a theme says of its own shader and never asks the user, brought up to
// date in a look kept of it: a theme made better since would otherwise be
// drawn the old way for whoever had touched it. A theme that offers those
// settings leaves them to the user.
void putShadersOf(const style::StyleDocument& theme, style::StyleDocument& kept) {
    static const QStringList told = {QStringLiteral("features"),  QStringLiteral("shader"),
                                     QStringLiteral("bufferA"),   QStringLiteral("particles"),
                                     QStringLiteral("renderScale"), QStringLiteral("fps")};

    for (const style::StyleLayer& layer : theme.layers()) {
        if (layer.type != QString::fromUtf8(style::kShadertoyType) ||
            theme.value(layer.id, told.first()).toString().contains(QStringLiteral("custom"))) {
            continue;
        }
        for (const QString& key : told) {
            kept.setValue(layer.id, key, theme.value(layer.id, key));
        }
    }
}

// A look with its words as they come, shown that way and in that card.
[[nodiscard]] style::StyleDocument withFreshWords(style::StyleDocument document,
                                                  const QString& lyricStyle, const QString& card) {
    putWordsOf(style::StyleDocument::defaults(), document);
    document.setValue(lyricsId(), kLyricStyle, lyricStyle);
    document.setValue(lyricsId(), kCardStyle, card);

    // The floating card and the single are things lying on the desktop with
    // no card round them: they are meant to take their shade and light from
    // the wallpaper, and come that way.
    if (card == QStringLiteral("float") || card == QStringLiteral("seven")) {
        document.setValue(lyricsId(), QStringLiteral("cardBlend"), true);
    }

    // The turntable and the slab of glass are twice as wide as they are
    // tall: at the height the other cards come in they would take up most
    // of the desktop, so these come small.
    if (card == QStringLiteral("vinyl") || card == QStringLiteral("glass")) {
        document.setValue(lyricsId(), QStringLiteral("cardSize"), kWideCardSize);
    }

    if (card == kNone) {
        for (const StyleRoom& room : kStyleRooms) {
            if (lyricStyle != QLatin1String(room.style)) {
                continue;
            }
            document.setValue(lyricsId(), QStringLiteral("widthFraction"), room.width);
            document.setValue(lyricsId(), QStringLiteral("linesBelow"), room.rowsBelow);
            if (room.accent != nullptr) {
                document.setValue(lyricsId(), QStringLiteral("accentColor"), QString::fromLatin1(room.accent));
            }
        }
    }
    return document;
}

}  // namespace

style::StyleDocument StyleEditor::firstLook() {
    return withFreshWords(style::StyleDocument::defaults(), kFirstStyle, kNone);
}

StyleEditor::StyleEditor(QObject* parent) : QObject(parent) {
    const QList<style::GroupSpec>& groups = style::styleSchema().groups();
    if (!groups.isEmpty()) {
        m_category = groups.first().id;
    }

    connect(this, &StyleEditor::documentChanged, this, &StyleEditor::shownChanged);

    m_history.append(m_document);
    m_style.setDocument(m_document);
    m_properties.rebuild(m_document, m_category, m_scope);
}

void StyleEditor::setDocument(const style::StyleDocument& document) {
    m_document = document;
    keepCategoryReachable();

    // A new editing session, so there is nothing behind this to go back to.
    m_history.clear();
    m_history.append(m_document);
    m_position = 0;
    m_gestureDepth = 0;

    m_style.setDocument(m_document);
    m_properties.rebuild(m_document, m_category, m_scope);
    rebuildGroupModels();

    emit historyChanged();
    emit documentChanged();
}

const style::StyleDocument& StyleEditor::document() const {
    return m_document;
}

style::StyleModel* StyleEditor::style() {
    return &m_style;
}

QVariantList StyleEditor::categories() const {
    return categoriesIn({});
}

QVariantList StyleEditor::shownCategories() const {
    return categoriesIn(m_scope);
}

QString StyleEditor::scope() const {
    return m_scope;
}

void StyleEditor::setScope(const QString& scope) {
    if (m_scope == scope) {
        return;
    }

    m_scope = scope;
    m_properties.rebuild(m_document, m_category, m_scope);
    rebuildGroupModels();
    emit shownChanged();
}

QVariantList StyleEditor::categoriesIn(const QString& scope) const {
    QVariantList listed;

    for (const style::GroupSpec& group : style::styleSchema().groups()) {
        if (!hasAnythingIn(group.id, scope)) {
            continue;
        }

        QVariantMap entry;
        entry.insert(QStringLiteral("id"), group.id);
        entry.insert(QStringLiteral("label"), group.label);
        listed.append(entry);
    }

    return listed;
}

bool StyleEditor::hasScene() const {
    for (const style::StyleLayer& layer : m_document.layers()) {
        if (layer.id != QString::fromUtf8(style::kLyricsLayerId) &&
            layer.id != QString::fromUtf8(style::kBackgroundLayerId)) {
            return true;
        }
    }
    return false;
}

bool StyleEditor::hasCard() const {
    const QString card = m_document.resolved(QString::fromUtf8(style::kLyricsLayerId))
                             .value(QStringLiteral("cardStyle"))
                             .toString();
    return !card.isEmpty() && card != QStringLiteral("none");
}

bool StyleEditor::hasLyricStyle() const {
    const QString chosen = m_document.resolved(QString::fromUtf8(style::kLyricsLayerId))
                               .value(QStringLiteral("lyricStyle"))
                               .toString();
    return !chosen.isEmpty() && chosen != QStringLiteral("none");
}

// Whether anything in this look belongs to that category.
//
// The schema declares every group there is; a look only has the elements it
// has. Showing a category with nothing under it would be a row that answers
// nothing when it is clicked.
bool StyleEditor::hasAnythingIn(const QString& group, const QString& scope) const {
    for (const style::StyleLayer& layer : m_document.layers()) {
        const style::LayerSchema* schema = style::styleSchema().layer(layer.type);
        if (schema == nullptr || !layerInScope(layer.id, scope)) {
            continue;
        }

        // Only a setting the panel would show as a row: one that applies to
        // this layer as it is, and is not one moved on the preview instead.
        // A shader that answers none of a group's settings has no group.
        const QVariantMap values = m_document.resolved(layer.id);
        for (const style::PropertySpec& spec : schema->properties) {
            if (spec.group == group && spec.appliesTo(values) &&
                spec.controlFor(values) != QStringLiteral("canvas")) {
                return true;
            }
        }
    }

    return false;
}

// Keeps the open category to one that is still there, which is what a look
// without shapes does to a panel that was showing them.
void StyleEditor::keepCategoryReachable() {
    if (hasAnythingIn(m_category)) {
        return;
    }

    const QVariantList offered = categories();
    m_category = offered.isEmpty() ? QString{}
                                   : offered.first().toMap().value(QStringLiteral("id")).toString();

    m_properties.rebuild(m_document, m_category, m_scope);
    emit categoryChanged();
}

QString StyleEditor::category() const {
    return m_category;
}

void StyleEditor::setCategory(const QString& category) {
    if (m_category == category || style::styleSchema().groupLabel(category).isEmpty() ||
        !hasAnythingIn(category)) {
        return;
    }

    m_category = category;
    m_properties.rebuild(m_document, m_category, m_scope);
    emit categoryChanged();
}

QAbstractItemModel* StyleEditor::properties() {
    return &m_properties;
}

StylePropertyModel* StyleEditor::propertiesFor(const QString& group) {
    if (StylePropertyModel* known = m_groupModels.value(group, nullptr)) {
        return known;
    }

    auto* model = new StylePropertyModel(this);
    model->rebuild(m_document, group, m_scope);
    m_groupModels.insert(group, model);
    return model;
}

void StyleEditor::rebuildGroupModels() {
    for (auto it = m_groupModels.cbegin(); it != m_groupModels.cend(); ++it) {
        it.value()->rebuild(m_document, it.key(), m_scope);
    }
}

bool StyleEditor::canUndo() const {
    return m_position > 0;
}

bool StyleEditor::canRedo() const {
    return m_position + 1 < m_history.size();
}

bool StyleEditor::isDefault() const {
    return m_kept.isEmpty() && m_document == firstLook();
}

QString StyleEditor::styleName() const {
    return m_document.name();
}

void StyleEditor::apply() {
    m_style.setDocument(m_document);

    // The values are taken again; the rows are not. A control the user is
    // dragging has to survive its own effect.
    m_properties.refresh(m_document);
    for (StylePropertyModel* model : std::as_const(m_groupModels)) {
        model->refresh(m_document);
    }

    emit documentChanged();
    emit previewRequested(m_document);
}

void StyleEditor::push() {
    // Whatever was ahead was undone and then edited over, so it is no longer
    // anywhere this history leads.
    while (m_history.size() > m_position + 1) {
        m_history.removeLast();
    }

    m_history.append(m_document);

    if (m_history.size() > kMaxHistory) {
        m_history.removeFirst();
    }

    m_position = static_cast<int>(m_history.size()) - 1;

    emit historyChanged();
    emit committed(m_document);
}

void StyleEditor::setValue(const QString& layerId, const QString& key, const QVariant& value) {
    // Choosing where something is anchored is choosing that place, as it
    // is: the nudge it was dragged by from wherever it was anchored before
    // is let go, in the same step, so that picking the middle again puts it
    // in the middle rather than where it was last dragged to. Picking the
    // place it is already anchored to puts it back there too.
    if (key == QStringLiteral("anchor")) {
        bool changed = m_document.setValue(layerId, key, value);
        const QVariantMap values = m_document.resolved(layerId);
        for (const char* nudge : {"offsetX", "offsetY"}) {
            const QString name = QString::fromLatin1(nudge);
            if (values.contains(name)) {
                changed = m_document.setValue(layerId, name, 0.0) || changed;
            }
        }
        // A thing in the scene has no nudge: it is where across and down
        // say, so the anchor puts those at that place on the screen, a
        // little in from the edges.
        if (!values.contains(QStringLiteral("offsetX")) && values.contains(QStringLiteral("x")) &&
            values.contains(QStringLiteral("y"))) {
            static const QStringList places = {
                QStringLiteral("topLeft"),    QStringLiteral("top"),    QStringLiteral("topRight"),
                QStringLiteral("left"),       QStringLiteral("center"), QStringLiteral("right"),
                QStringLiteral("bottomLeft"), QStringLiteral("bottom"), QStringLiteral("bottomRight"),
            };
            const qsizetype at = places.indexOf(value.toString());
            if (at >= 0) {
                static constexpr qreal kAcross[] = {0.18, 0.5, 0.82};
                static constexpr qreal kDown[] = {0.2, 0.5, 0.8};
                changed = m_document.setValue(layerId, QStringLiteral("x"), kAcross[at % 3]) || changed;
                changed = m_document.setValue(layerId, QStringLiteral("y"), kDown[at / 3]) || changed;
            }
        }
        if (!changed) {
            return;
        }
        apply();
        if (m_gestureDepth == 0) {
            push();
        }
        return;
    }

    // Another way of showing the words, or another card: it comes with its
    // own settings, and the ones of the one put away are kept for it.
    if (layerId == lyricsId() && (key == kLyricStyle || key == kCardStyle)) {
        style::StyleDocument tried = m_document;
        if (!tried.setValue(layerId, key, value)) {
            return;
        }
        const style::StyleDocument chosen = documentWith(key, tried.value(layerId, key).toString());
        keepWords();
        m_document = chosen;
        keepCategoryReachable();
        apply();
        if (m_gestureDepth == 0) {
            push();
        }
        return;
    }

    if (!m_document.setValue(layerId, key, value)) {
        return;
    }

    apply();

    if (m_gestureDepth == 0) {
        push();
    }
}

const QHash<QString, style::StyleDocument>& StyleEditor::kept() const {
    return m_kept;
}

void StyleEditor::setKept(const QHash<QString, style::StyleDocument>& kept) {
    m_kept = kept;
}

style::StyleDocument StyleEditor::documentWith(const QString& key, const QString& id) const {
    QString lyricStyle = wordsValue(m_document, kLyricStyle);
    QString card = wordsValue(m_document, kCardStyle);

    if (key == kCardStyle) {
        // A card has its words in it whatever is chosen for the ones on the
        // wallpaper, and leaves that as it was: none of them stays none.
        card = id;
    } else {
        lyricStyle = id;
        // A card shows its words its own way, so a style chosen for the
        // words would do nothing while one is up. Choosing one is choosing
        // the words on the wallpaper: the card goes. Having none of those
        // is no style, and has nothing to do with the card or its words.
        if (lyricStyle != kNone) {
            card = kNone;
        }
    }

    style::StyleDocument chosen = withFreshWords(m_document, lyricStyle, card);
    const QString wanted = wordsKeyOf(chosen);

    // The same card or style still: only the other of the two changed.
    if (wanted == wordsKeyOf(m_document)) {
        putWordsOf(m_document, chosen);
    } else if (const auto kept = m_kept.constFind(wanted); kept != m_kept.constEnd()) {
        putWordsOf(*kept, chosen);
    } else {
        return chosen;
    }
    chosen.setValue(lyricsId(), kLyricStyle, lyricStyle);
    chosen.setValue(lyricsId(), kCardStyle, card);
    return chosen;
}

void StyleEditor::keepWords() {
    // Nothing to keep of one left as it came.
    if (wordsAreDefault()) {
        m_kept.remove(wordsKeyOf(m_document));
        return;
    }

    style::StyleDocument words = style::StyleDocument::defaults();
    putWordsOf(m_document, words);
    m_kept.insert(wordsKeyOf(m_document), words);
}

bool StyleEditor::wordsAreDefault() const {
    return m_document == withFreshWords(m_document, wordsValue(m_document, kLyricStyle),
                                        wordsValue(m_document, kCardStyle));
}

void StyleEditor::resetWords() {
    if (wordsAreDefault()) {
        return;
    }

    m_document = withFreshWords(m_document, wordsValue(m_document, kLyricStyle),
                                wordsValue(m_document, kCardStyle));
    apply();
    push();
}

void StyleEditor::setSceneStacking(const QString& stacking) {
    bool changed = false;
    for (const QString& id : m_document.layerIds()) {
        if (layerInScope(id, QStringLiteral("scene"))) {
            changed = m_document.setValue(id, QStringLiteral("stacking"), stacking) || changed;
        }
    }
    if (changed) {
        apply();
        push();
    }
}

// One setting back to how it comes. For the words that is how the card or the
// style in hand comes, which is not always the plain default.
bool StyleEditor::putBack(const QString& layerId, const QString& key) {
    if (layerId == lyricsId()) {
        const style::StyleDocument fresh = withFreshWords(
            m_document, wordsValue(m_document, kLyricStyle), wordsValue(m_document, kCardStyle));
        if (!fresh.isDefault(layerId, key)) {
            return m_document.setValue(layerId, key, fresh.value(layerId, key));
        }
    }
    return m_document.resetValue(layerId, key);
}

void StyleEditor::resetValue(const QString& layerId, const QString& key) {
    if (!putBack(layerId, key)) {
        return;
    }

    apply();
    push();
}

void StyleEditor::resetGroup(const QString& group) {
    bool changed = false;

    for (const style::StyleLayer& layer : m_document.layers()) {
        const style::LayerSchema* schema = style::styleSchema().layer(layer.type);
        if (schema == nullptr || !layerInScope(layer.id, m_scope)) {
            continue;
        }

        const QVariantMap values = m_document.resolved(layer.id);
        for (const style::PropertySpec& spec : schema->properties) {
            // Only what the section shows as rows: a setting it does not
            // offer just now, or one picked from the gallery or dragged on
            // the preview, is not the user's to have reset without seeing it.
            if (spec.group != group || !spec.appliesTo(values) ||
                spec.controlFor(values) == QStringLiteral("canvas") ||
                spec.controlFor(values) == QStringLiteral("cards")) {
                continue;
            }
            changed = putBack(layer.id, spec.key) || changed;
        }
    }

    if (!changed) {
        return;
    }

    apply();
    push();
}

void StyleEditor::resetAll() {
    if (isDefault()) {
        return;
    }

    m_document = firstLook();
    m_kept.clear();
    keepCategoryReachable();

    // A step like any other, so a reset can be taken back.
    apply();
    push();
}

void StyleEditor::applyTheme(const style::StyleDocument& document) {
    if (hasScene()) {
        // The theme in use already, with whatever was changed on it.
        if (m_document.name() == document.name() && m_document.layerIds() == document.layerIds()) {
            return;
        }
        m_kept.insert(themeKeyOf(m_document), m_document);
    }

    // A theme that has since become a different scene comes as it is now.
    const auto kept = m_kept.constFind(themeKeyOf(document));
    if (kept == m_kept.constEnd() || kept->layerIds() != document.layerIds()) {
        useTheme(document);
        return;
    }

    style::StyleDocument chosen = *kept;
    putWordsOf(document, chosen);
    putShadersOf(document, chosen);
    useTheme(chosen);
}

void StyleEditor::takeTheme(const style::StyleDocument& document) {
    m_kept.remove(themeKeyOf(document));
    useTheme(document);
}

void StyleEditor::useTheme(const style::StyleDocument& document) {
    if (m_document == document) {
        return;
    }

    m_document = document;
    keepCategoryReachable();

    apply();
    push();
}

void StyleEditor::beginGesture() {
    ++m_gestureDepth;
}

void StyleEditor::endGesture() {
    if (m_gestureDepth == 0) {
        return;
    }

    --m_gestureDepth;
    if (m_gestureDepth > 0) {
        return;
    }

    // One step for the whole gesture, and none at all for a gesture that
    // ended where it started.
    if (m_document != m_history.at(m_position)) {
        push();
    }
}

void StyleEditor::undo() {
    if (!canUndo()) {
        return;
    }

    --m_position;
    m_document = m_history.at(m_position);

    apply();
    emit historyChanged();

    // Undoing changes the look the application keeps, not just the one it
    // shows.
    emit committed(m_document);
}

void StyleEditor::redo() {
    if (!canRedo()) {
        return;
    }

    ++m_position;
    m_document = m_history.at(m_position);

    apply();
    emit historyChanged();
    emit committed(m_document);
}

}  // namespace lw::app
