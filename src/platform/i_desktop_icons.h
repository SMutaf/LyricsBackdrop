#pragma once

#include <QImage>
#include <QList>
#include <QObject>
#include <QRect>
#include <QString>

#include <memory>

namespace lw::platform {

// One icon, where the desktop actually has it.
struct DesktopIcon {
    QString name;

    // The room the shell gives it, in pixels of the screen, so that drawing
    // it over a scaled copy of the screen needs no arithmetic of its own.
    QRect cell;

    // Null when the shell would not give one up, which is a reason to draw
    // the name and nothing else rather than a reason to give up on the row.
    QImage image;
};

// The desktop's icons, for the editor's preview to draw.
//
// The lyrics are drawn behind the real icons on the real desktop. The
// preview has no icons behind it, so somebody placing their words has to
// imagine what they are placing them around. These are what it draws
// instead: the real icons, where they really are.
//
// Nothing here polls. The shell has no way to say that an icon was dragged,
// so the icons are read when somebody opens the window that draws them and
// whenever the desktop reports a change big enough to notice.
class IDesktopIcons : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;
    ~IDesktopIcons() override = default;

    // Asks the desktop again, and reports `changed` if the answer differs.
    virtual void refresh() = 0;

    [[nodiscard]] virtual QList<DesktopIcon> icons() const = 0;

signals:
    void changed();
};

// The reader for this platform, or nothing where the desktop's icons are not
// ours to find. A preview with no icons in it is the right answer there.
[[nodiscard]] std::unique_ptr<IDesktopIcons> createDesktopIcons();

}  // namespace lw::platform
