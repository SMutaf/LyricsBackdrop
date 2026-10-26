#include "platform/wallpaper_host_factory.h"
#include "platform/windows/windows_wallpaper_host.h"

#include <memory>

namespace lw::platform {

std::unique_ptr<IWallpaperHost> createWallpaperHost() {
    return std::make_unique<WindowsWallpaperHost>();
}

}  // namespace lw::platform
