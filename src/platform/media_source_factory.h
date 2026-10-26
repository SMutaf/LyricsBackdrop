#pragma once

#include <memory>

namespace lw::core {
class IClock;
class IMediaSource;
}  // namespace lw::core

namespace lw::platform {

// Creates the media source for the platform this build targets. CMake
// compiles exactly one implementation of this function, so callers never
// mention a platform by name.
//
// The clock must outlive the returned source. A null return means the current
// platform has no implementation yet.
[[nodiscard]] std::unique_ptr<core::IMediaSource> createMediaSource(const core::IClock& clock);

}  // namespace lw::platform
