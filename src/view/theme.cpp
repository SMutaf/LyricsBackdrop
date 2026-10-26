#include "view/theme.h"

#include <QJsonValue>
#include <QStringList>

#include <algorithm>

namespace lw::view {
namespace {

// Reading helpers that leave the current value alone when a theme file does
// not mention a setting. That is what lets a theme override one colour and
// inherit everything else.

void readString(const QJsonObject& object, const QString& key, QString& target) {
    const QJsonValue value = object.value(key);
    if (value.isString()) {
        target = value.toString();
    }
}

void readInt(const QJsonObject& object, const QString& key, int& target, int minimum, int maximum) {
    const QJsonValue value = object.value(key);
    if (value.isDouble()) {
        target = std::clamp(value.toInt(target), minimum, maximum);
    }
}

void readReal(
    const QJsonObject& object, const QString& key, qreal& target, qreal minimum, qreal maximum) {
    const QJsonValue value = object.value(key);
    if (value.isDouble()) {
        target = std::clamp(value.toDouble(target), minimum, maximum);
    }
}

void readColor(const QJsonObject& object, const QString& key, QColor& target) {
    const QJsonValue value = object.value(key);
    if (!value.isString()) {
        return;
    }

    // An unreadable colour is ignored rather than applied as black on black.
    const QColor parsed = QColor::fromString(value.toString());
    if (parsed.isValid()) {
        target = parsed;
    }
}

const QStringList& alignments() {
    static const QStringList values = {
        QStringLiteral("left"),
        QStringLiteral("center"),
        QStringLiteral("right"),
    };
    return values;
}

}  // namespace

Theme::Theme(QObject* parent) : QObject(parent) {
    resetToDefaults();
}

void Theme::resetToDefaults() {
    m_name = QStringLiteral("Default");

    m_fontFamily.clear();
    m_fontSizePx = 34;
    m_fontWeight = 500;

    m_activeLineColor = QColor(0xff, 0xff, 0xff);
    m_inactiveLineColor = QColor(0xe6, 0xe6, 0xe6);
    m_statusColor = QColor(0xf0, 0xf0, 0xf0);
    m_scrimColor = QColor(0x00, 0x00, 0x00);
    m_shadowColor = QColor(0x00, 0x00, 0x00);

    m_horizontalAlignment = QStringLiteral("center");
    m_verticalAnchor = 0.5;

    m_linesAbove = 3;
    m_linesBelow = 4;
    m_lineSpacingPx = 14;
    m_sideMarginPx = 72;
    m_maxWidthFraction = 0.62;

    m_animationDurationMs = 400;
    m_fadeDurationMs = 700;
    m_scrimOpacity = 0.38;
    m_inactiveOpacity = 0.45;
    m_inactiveScale = 0.84;
    m_pausedOpacity = 0.55;
    m_shadowOpacity = 0.7;
    m_shadowOffsetPx = 2;

    emit changed();
}

void Theme::setFromJson(const QJsonObject& object) {
    readString(object, QStringLiteral("name"), m_name);

    const QJsonObject font = object.value(QStringLiteral("font")).toObject();
    readString(font, QStringLiteral("family"), m_fontFamily);
    readInt(font, QStringLiteral("sizePx"), m_fontSizePx, 8, 400);
    readInt(font, QStringLiteral("weight"), m_fontWeight, 100, 900);

    const QJsonObject colors = object.value(QStringLiteral("colors")).toObject();
    readColor(colors, QStringLiteral("activeLine"), m_activeLineColor);
    readColor(colors, QStringLiteral("inactiveLine"), m_inactiveLineColor);
    readColor(colors, QStringLiteral("status"), m_statusColor);
    readColor(colors, QStringLiteral("scrim"), m_scrimColor);
    readColor(colors, QStringLiteral("shadow"), m_shadowColor);

    const QJsonObject layout = object.value(QStringLiteral("layout")).toObject();
    QString alignment = m_horizontalAlignment;
    readString(layout, QStringLiteral("horizontalAlignment"), alignment);
    if (alignments().contains(alignment)) {
        m_horizontalAlignment = alignment;
    }
    readReal(layout, QStringLiteral("verticalAnchor"), m_verticalAnchor, 0.05, 0.95);
    readInt(layout, QStringLiteral("linesAbove"), m_linesAbove, 0, 12);
    readInt(layout, QStringLiteral("linesBelow"), m_linesBelow, 0, 12);
    readInt(layout, QStringLiteral("lineSpacingPx"), m_lineSpacingPx, 0, 200);
    readInt(layout, QStringLiteral("sideMarginPx"), m_sideMarginPx, 0, 2000);
    readReal(layout, QStringLiteral("maxWidthFraction"), m_maxWidthFraction, 0.1, 1.0);

    const QJsonObject effects = object.value(QStringLiteral("effects")).toObject();
    readInt(effects, QStringLiteral("animationDurationMs"), m_animationDurationMs, 0, 5000);
    readInt(effects, QStringLiteral("fadeDurationMs"), m_fadeDurationMs, 0, 5000);
    readReal(effects, QStringLiteral("scrimOpacity"), m_scrimOpacity, 0.0, 1.0);
    readReal(effects, QStringLiteral("inactiveOpacity"), m_inactiveOpacity, 0.0, 1.0);
    readReal(effects, QStringLiteral("inactiveScale"), m_inactiveScale, 0.2, 2.0);
    readReal(effects, QStringLiteral("pausedOpacity"), m_pausedOpacity, 0.0, 1.0);
    readReal(effects, QStringLiteral("shadowOpacity"), m_shadowOpacity, 0.0, 1.0);
    readInt(effects, QStringLiteral("shadowOffsetPx"), m_shadowOffsetPx, 0, 40);

    emit changed();
}

QJsonObject Theme::toJson() const {
    QJsonObject font;
    font.insert(QStringLiteral("family"), m_fontFamily);
    font.insert(QStringLiteral("sizePx"), m_fontSizePx);
    font.insert(QStringLiteral("weight"), m_fontWeight);

    QJsonObject colors;
    colors.insert(QStringLiteral("activeLine"), m_activeLineColor.name());
    colors.insert(QStringLiteral("inactiveLine"), m_inactiveLineColor.name());
    colors.insert(QStringLiteral("status"), m_statusColor.name());
    colors.insert(QStringLiteral("scrim"), m_scrimColor.name());
    colors.insert(QStringLiteral("shadow"), m_shadowColor.name());

    QJsonObject layout;
    layout.insert(QStringLiteral("horizontalAlignment"), m_horizontalAlignment);
    layout.insert(QStringLiteral("verticalAnchor"), m_verticalAnchor);
    layout.insert(QStringLiteral("linesAbove"), m_linesAbove);
    layout.insert(QStringLiteral("linesBelow"), m_linesBelow);
    layout.insert(QStringLiteral("lineSpacingPx"), m_lineSpacingPx);
    layout.insert(QStringLiteral("sideMarginPx"), m_sideMarginPx);
    layout.insert(QStringLiteral("maxWidthFraction"), m_maxWidthFraction);

    QJsonObject effects;
    effects.insert(QStringLiteral("animationDurationMs"), m_animationDurationMs);
    effects.insert(QStringLiteral("fadeDurationMs"), m_fadeDurationMs);
    effects.insert(QStringLiteral("scrimOpacity"), m_scrimOpacity);
    effects.insert(QStringLiteral("inactiveOpacity"), m_inactiveOpacity);
    effects.insert(QStringLiteral("inactiveScale"), m_inactiveScale);
    effects.insert(QStringLiteral("pausedOpacity"), m_pausedOpacity);
    effects.insert(QStringLiteral("shadowOpacity"), m_shadowOpacity);
    effects.insert(QStringLiteral("shadowOffsetPx"), m_shadowOffsetPx);

    QJsonObject object;
    object.insert(QStringLiteral("name"), m_name);
    object.insert(QStringLiteral("font"), font);
    object.insert(QStringLiteral("colors"), colors);
    object.insert(QStringLiteral("layout"), layout);
    object.insert(QStringLiteral("effects"), effects);
    return object;
}

}  // namespace lw::view
