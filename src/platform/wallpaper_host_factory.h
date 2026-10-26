#pragma once

#include <memory>

namespace lw::platform {

class IWallpaperHost;

// Creates the wallpaper host for the platform this build targets. CMake
// compiles exactly one implementation, so callers never name a platform.
//
// A null return means this platform puts the view on the desktop some other
// way: on KDE the view is a plugin the desktop shell loads, and there is no
// window for the application to place.
[[nodiscard]] std::unique_ptr<IWallpaperHost> createWallpaperHost();

}  // namespace lw::platform
