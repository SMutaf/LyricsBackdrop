#pragma once

#include "platform/i_desktop_icons.h"

#include <QList>

namespace lw::platform {

// The desktop's icons, read from the shell.
//
// Windows will say where its icons are, but not by answering a question:
// the desktop's view has to be found through the shell's own automation,
// which hands back the same folder view Explorer is drawing. Asking that
// view is the supported way, and the only one that does not involve writing
// a structure into Explorer's memory and reading it back.
//
// Nothing is read until somebody asks. A desktop nobody is looking at costs
// nothing, and the shell has no notification for an icon being dragged.
class WindowsDesktopIcons final : public IDesktopIcons {
    Q_OBJECT

public:
    explicit WindowsDesktopIcons(QObject* parent = nullptr);

    void refresh() override;
    [[nodiscard]] QList<DesktopIcon> icons() const override;

private:
    QList<DesktopIcon> m_icons;
};

}  // namespace lw::platform
