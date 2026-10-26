#pragma once

#include <QColor>
#include <QJsonObject>
#include <QObject>
#include <QString>

namespace lw::view {

// Everything about how the lyrics look, read from a theme file.
//
// A theme is data. Adding one means adding a JSON file and nothing else, which
// is why the view asks this object for every number it draws with rather than
// having any of them written into the QML.
//
// It is a QObject so that QML can read it and, more importantly, so that a
// theme changed in the settings window redraws what is already on screen
// instead of waiting for a restart. Every property reports through one signal:
// a theme changes all at once or not at all.
class Theme : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString name MEMBER m_name NOTIFY changed)

    // An empty family means the system's own interface font, which is the
    // right default: it is the one font every desktop is certain to have.
    Q_PROPERTY(QString fontFamily MEMBER m_fontFamily NOTIFY changed)
    Q_PROPERTY(int fontSizePx MEMBER m_fontSizePx NOTIFY changed)
    Q_PROPERTY(int fontWeight MEMBER m_fontWeight NOTIFY changed)

    Q_PROPERTY(QColor activeLineColor MEMBER m_activeLineColor NOTIFY changed)
    Q_PROPERTY(QColor inactiveLineColor MEMBER m_inactiveLineColor NOTIFY changed)
    Q_PROPERTY(QColor statusColor MEMBER m_statusColor NOTIFY changed)
    Q_PROPERTY(QColor scrimColor MEMBER m_scrimColor NOTIFY changed)
    Q_PROPERTY(QColor shadowColor MEMBER m_shadowColor NOTIFY changed)

    // "left", "center" or "right".
    Q_PROPERTY(QString horizontalAlignment MEMBER m_horizontalAlignment NOTIFY changed)

    // Where the active line sits, as a fraction of the height. One half is
    // the middle of the screen.
    Q_PROPERTY(qreal verticalAnchor MEMBER m_verticalAnchor NOTIFY changed)

    Q_PROPERTY(int linesAbove MEMBER m_linesAbove NOTIFY changed)
    Q_PROPERTY(int linesBelow MEMBER m_linesBelow NOTIFY changed)
    Q_PROPERTY(int lineSpacingPx MEMBER m_lineSpacingPx NOTIFY changed)
    Q_PROPERTY(int sideMarginPx MEMBER m_sideMarginPx NOTIFY changed)

    // Lyrics across a whole ultrawide screen are unreadable, so the text
    // column is kept to a fraction of the width.
    Q_PROPERTY(qreal maxWidthFraction MEMBER m_maxWidthFraction NOTIFY changed)

    // How long the scroll to a new line takes.
    Q_PROPERTY(int animationDurationMs MEMBER m_animationDurationMs NOTIFY changed)

    // How long the lyrics take to fade away when nothing is playing.
    Q_PROPERTY(int fadeDurationMs MEMBER m_fadeDurationMs NOTIFY changed)

    // The dim area behind the text that makes it readable over any wallpaper.
    Q_PROPERTY(qreal scrimOpacity MEMBER m_scrimOpacity NOTIFY changed)

    Q_PROPERTY(qreal inactiveOpacity MEMBER m_inactiveOpacity NOTIFY changed)
    Q_PROPERTY(qreal inactiveScale MEMBER m_inactiveScale NOTIFY changed)

    // Paused lyrics stay on screen but step back a little.
    Q_PROPERTY(qreal pausedOpacity MEMBER m_pausedOpacity NOTIFY changed)

    Q_PROPERTY(qreal shadowOpacity MEMBER m_shadowOpacity NOTIFY changed)
    Q_PROPERTY(int shadowOffsetPx MEMBER m_shadowOffsetPx NOTIFY changed)

public:
    explicit Theme(QObject* parent = nullptr);

    // Reads a theme. Anything missing keeps the value it already had, so a
    // theme file may set only what it wants to differ from the default and a
    // malformed one leaves a usable view rather than an invisible one.
    void setFromJson(const QJsonObject& object);

    [[nodiscard]] QJsonObject toJson() const;

    // The compiled-in theme, which is also what every theme file falls back
    // to field by field.
    void resetToDefaults();

signals:
    void changed();

private:
    QString m_name;

    QString m_fontFamily;
    int m_fontSizePx = 34;
    int m_fontWeight = 500;

    QColor m_activeLineColor;
    QColor m_inactiveLineColor;
    QColor m_statusColor;
    QColor m_scrimColor;
    QColor m_shadowColor;

    QString m_horizontalAlignment;
    qreal m_verticalAnchor = 0.5;

    int m_linesAbove = 3;
    int m_linesBelow = 4;
    int m_lineSpacingPx = 14;
    int m_sideMarginPx = 72;
    qreal m_maxWidthFraction = 0.62;

    int m_animationDurationMs = 400;
    int m_fadeDurationMs = 700;
    qreal m_scrimOpacity = 0.38;
    qreal m_inactiveOpacity = 0.45;
    qreal m_inactiveScale = 0.84;
    qreal m_pausedOpacity = 0.55;
    qreal m_shadowOpacity = 0.7;
    int m_shadowOffsetPx = 2;
};

}  // namespace lw::view
