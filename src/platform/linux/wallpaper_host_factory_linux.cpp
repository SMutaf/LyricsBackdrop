#include "platform/wallpaper_host_factory.h"

#include <memory>

namespace lw::platform {

std::unique_ptr<IWallpaperHost> createWallpaperHost() {
    // On KDE the view is not a window the application places: it is a plugin
    // the desktop shell loads and draws itself. There is nothing here to
    // host, which is why this is empty rather than unimplemented.
    return nullptr;
}

}  // namespace lw::platform
