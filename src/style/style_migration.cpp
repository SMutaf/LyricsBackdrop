#include "style/style_migration.h"

#include "style/property_schema.h"

#include <QJsonValue>
#include <QStringList>
#include <QVariant>

#include <algorithm>

namespace lw::style {
namespace {

const QString kLayersKey = QStringLiteral("layers");

// The sections an old theme file had. Any one of them is enough to recognise
// the shape.
const QStringList& legacySections() {
    static const QStringList sections = {
        QStringLiteral("font"),
        QStringLiteral("colors"),
        QStringLiteral("layout"),
        QStringLiteral("effects"),
    };
    return sections;
}

[[nodiscard]] QVariant asVariant(const QJsonValue& value) {
    switch (value.type()) {
    case QJsonValue::Bool:
        return value.toBool();
    case QJsonValue::Double:
        return value.toDouble();
    case QJsonValue::String:
        return value.toString();
    default:
        return {};
    }
}

// Moves one value across, if the old file had it at all. A value the schema
// refuses is left behind: the document keeps its default, which is the same
// thing the old reader did with a value it could not use.
void carry(StyleDocument& document,
           const QJsonObject& section,
           const QString& oldKey,
           const char* layerId,
           const char* key) {
    if (!section.contains(oldKey)) {
        return;
    }

    const QVariant value = asVariant(section.value(oldKey));
    if (!value.isValid()) {
        return;
    }

    document.setValue(QString::fromUtf8(layerId), QString::fromUtf8(key), value);
}

// The old file placed the text column with one word, which said both where
// the column sat and how the words lined up inside it. Those are two
// properties now, and the word means the same thing for both.
void carryAlignment(StyleDocument& document, const QString& alignment) {
    static const QStringList known = {
        QStringLiteral("left"),
        QStringLiteral("center"),
        QStringLiteral("right"),
    };

    if (!known.contains(alignment)) {
        return;
    }

    const QString lyrics = QString::fromUtf8(kLyricsLayerId);
    document.setValue(lyrics, QStringLiteral("anchor"), alignment);
    document.setValue(lyrics, QStringLiteral("textAlignment"), alignment);
}

}  // namespace

bool looksLikeLegacyTheme(const QJsonObject& object) {
    if (object.value(kLayersKey).isArray()) {
        return false;
    }

    return std::any_of(
        legacySections().cbegin(), legacySections().cend(), [&object](const QString& section) {
            return object.value(section).isObject();
        });
}

void applyLegacyTheme(StyleDocument& document, const QJsonObject& theme) {
    if (theme.value(QStringLiteral("name")).isString()) {
        document.setName(theme.value(QStringLiteral("name")).toString());
    }

    const QJsonObject font = theme.value(QStringLiteral("font")).toObject();
    carry(document, font, QStringLiteral("family"), kLyricsLayerId, "fontFamily");
    carry(document, font, QStringLiteral("sizePx"), kLyricsLayerId, "fontSizePx");
    carry(document, font, QStringLiteral("weight"), kLyricsLayerId, "fontWeight");

    const QJsonObject colors = theme.value(QStringLiteral("colors")).toObject();
    carry(document, colors, QStringLiteral("activeLine"), kLyricsLayerId, "activeColor");
    carry(document, colors, QStringLiteral("inactiveLine"), kLyricsLayerId, "inactiveColor");
    carry(document, colors, QStringLiteral("status"), kLyricsLayerId, "statusColor");
    carry(document, colors, QStringLiteral("shadow"), kLyricsLayerId, "shadowColor");

    // The dim area behind the words belongs to the background layer now.
    carry(document, colors, QStringLiteral("scrim"), kBackgroundLayerId, "dimColor");

    const QJsonObject layout = theme.value(QStringLiteral("layout")).toObject();
    carryAlignment(document, layout.value(QStringLiteral("horizontalAlignment")).toString());

    // The old anchor was where the current line sat, as a fraction of the
    // height. The box is placed instead of the line now, so the same place is
    // asked for as a nudge away from the middle.
    const QJsonValue anchor = layout.value(QStringLiteral("verticalAnchor"));
    if (anchor.isDouble()) {
        document.setValue(
            QString::fromUtf8(kLyricsLayerId), QStringLiteral("offsetY"), anchor.toDouble() - 0.5);
    }

    carry(document, layout, QStringLiteral("linesAbove"), kLyricsLayerId, "linesAbove");
    carry(document, layout, QStringLiteral("linesBelow"), kLyricsLayerId, "linesBelow");
    carry(document, layout, QStringLiteral("lineSpacingPx"), kLyricsLayerId, "lineSpacingPx");
    carry(document, layout, QStringLiteral("sideMarginPx"), kLyricsLayerId, "marginPx");
    carry(document, layout, QStringLiteral("maxWidthFraction"), kLyricsLayerId, "widthFraction");

    const QJsonObject effects = theme.value(QStringLiteral("effects")).toObject();
    carry(document, effects, QStringLiteral("animationDurationMs"), kLyricsLayerId, "durationMs");
    carry(document, effects, QStringLiteral("fadeDurationMs"), kLyricsLayerId, "fadeDurationMs");
    carry(document, effects, QStringLiteral("inactiveOpacity"), kLyricsLayerId, "inactiveOpacity");
    carry(document, effects, QStringLiteral("inactiveScale"), kLyricsLayerId, "inactiveScale");
    carry(document, effects, QStringLiteral("pausedOpacity"), kLyricsLayerId, "pausedOpacity");
    carry(document, effects, QStringLiteral("shadowOpacity"), kLyricsLayerId, "shadowOpacity");
    carry(document, effects, QStringLiteral("shadowOffsetPx"), kLyricsLayerId, "shadowOffsetPx");

    carry(document, effects, QStringLiteral("scrimOpacity"), kBackgroundLayerId, "dimOpacity");
}

void applyLegacyAppearance(StyleDocument& document, const QJsonObject& appearance) {
    const QString lyrics = QString::fromUtf8(kLyricsLayerId);

    // Zero meant "whatever the theme says", so it is not a size to apply.
    const int fontSizePx = appearance.value(QStringLiteral("fontSizePx")).toInt(0);
    if (fontSizePx > 0) {
        document.setValue(lyrics, QStringLiteral("fontSizePx"), fontSizePx);
    }

    carryAlignment(document, appearance.value(QStringLiteral("horizontalAlignment")).toString());

    // Negative meant the same thing for the line counts.
    const int linesAbove = appearance.value(QStringLiteral("linesAbove")).toInt(-1);
    if (linesAbove >= 0) {
        document.setValue(lyrics, QStringLiteral("linesAbove"), linesAbove);
    }

    const int linesBelow = appearance.value(QStringLiteral("linesBelow")).toInt(-1);
    if (linesBelow >= 0) {
        document.setValue(lyrics, QStringLiteral("linesBelow"), linesBelow);
    }
}

StyleDocument readStyleOrLegacy(const QJsonObject& object, QStringList* problems) {
    if (!looksLikeLegacyTheme(object)) {
        return StyleDocument::fromJson(object, problems);
    }

    if (problems != nullptr) {
        problems->append(QStringLiteral("read as a theme file from before the style document"));
    }

    StyleDocument document = StyleDocument::defaults();
    applyLegacyTheme(document, object);
    return document;
}

}  // namespace lw::style
