#include "platform/linux/kde_wallpaper_host.h"
#include "platform/wallpaper_host_factory.h"

#include <memory>

namespace lw::platform {

std::unique_ptr<IWallpaperHost> createWallpaperHost() {
    // It places nothing, because here the view is a plugin the desktop shell
    // loads. What it does is read the wallpaper the user had before they
    // switched, so the plugin can keep drawing it.
    return std::make_unique<KdeWallpaperHost>();
}

}  // namespace lw::platform
