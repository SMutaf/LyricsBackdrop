#include "app/style_editor.h"

#include "style/property_schema.h"

#include <QVariantMap>

#include <utility>

namespace lw::app {

StyleEditor::StyleEditor(QObject* parent) : QObject(parent) {
    const QList<style::GroupSpec>& groups = style::styleSchema().groups();
    if (!groups.isEmpty()) {
        m_category = groups.first().id;
    }

    m_history.append(m_document);
    m_style.setDocument(m_document);
    m_properties.rebuild(m_document, m_category);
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
    m_properties.rebuild(m_document, m_category);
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
    QVariantList listed;

    for (const style::GroupSpec& group : style::styleSchema().groups()) {
        if (!hasAnythingIn(group.id)) {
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
            layer.id != QString::fromUtf8(style::kBackgroundLayerId) &&
            layer.type != QString::fromUtf8(style::kBloomType)) {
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
bool StyleEditor::hasAnythingIn(const QString& group) const {
    for (const style::StyleLayer& layer : m_document.layers()) {
        const style::LayerSchema* schema = style::styleSchema().layer(layer.type);
        if (schema == nullptr) {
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

    m_properties.rebuild(m_document, m_category);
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
    m_properties.rebuild(m_document, m_category);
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
    model->rebuild(m_document, group);
    m_groupModels.insert(group, model);
    return model;
}

void StyleEditor::rebuildGroupModels() {
    for (auto it = m_groupModels.cbegin(); it != m_groupModels.cend(); ++it) {
        it.value()->rebuild(m_document, it.key());
    }
}

bool StyleEditor::canUndo() const {
    return m_position > 0;
}

bool StyleEditor::canRedo() const {
    return m_position + 1 < m_history.size();
}

bool StyleEditor::isDefault() const {
    return m_document == style::StyleDocument::defaults();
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

    if (!m_document.setValue(layerId, key, value)) {
        return;
    }

    // A card is a frame for the words. Chosen while there are no words to
    // put in it, it would be nothing at all, so the words come back with
    // it, in the plain list, as one step that one undo takes back.
    const QString lyrics = QString::fromUtf8(style::kLyricsLayerId);
    if (layerId == lyrics && key == QStringLiteral("cardStyle") &&
        value.toString() != QStringLiteral("none") &&
        m_document.resolved(lyrics).value(QStringLiteral("lyricStyle")).toString() ==
            QStringLiteral("none")) {
        m_document.setValue(lyrics, QStringLiteral("lyricStyle"), QStringLiteral("list"));
    }

    // The floating card is the words lying on the desktop with nothing
    // round them: it is meant to take its shade and light from the
    // wallpaper, and comes chosen that way, whatever another card was
    // left at.
    if (layerId == lyrics && key == QStringLiteral("cardStyle") &&
        value.toString() == QStringLiteral("float")) {
        m_document.setValue(lyrics, QStringLiteral("cardBlend"), true);
    }

    // A card shows its words its own way, so a style chosen for the words
    // would do nothing while one is up. Choosing one is choosing the words on
    // the wallpaper, the way its picture shows them: the card goes, in the
    // same step.
    if (layerId == lyrics && key == QStringLiteral("lyricStyle") &&
        value.toString() != QStringLiteral("none") &&
        m_document.resolved(lyrics).value(QStringLiteral("cardStyle")).toString() !=
            QStringLiteral("none")) {
        m_document.setValue(lyrics, QStringLiteral("cardStyle"), QStringLiteral("none"));
    }

    apply();

    if (m_gestureDepth == 0) {
        push();
    }
}

void StyleEditor::resetValue(const QString& layerId, const QString& key) {
    if (!m_document.resetValue(layerId, key)) {
        return;
    }

    apply();
    push();
}

void StyleEditor::resetGroup(const QString& group) {
    bool changed = false;

    for (const style::StyleLayer& layer : m_document.layers()) {
        const style::LayerSchema* schema = style::styleSchema().layer(layer.type);
        if (schema == nullptr) {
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
            changed = m_document.resetValue(layer.id, spec.key) || changed;
        }
    }

    if (!changed) {
        return;
    }

    apply();
    push();
}

void StyleEditor::resetAll() {
    const style::StyleDocument defaults = style::StyleDocument::defaults();
    if (m_document == defaults) {
        return;
    }

    m_document = defaults;

    // A step like any other, so a reset can be taken back.
    apply();
    push();
}

void StyleEditor::applyTheme(const style::StyleDocument& document) {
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
