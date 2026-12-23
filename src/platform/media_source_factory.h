#pragma once

#include <QString>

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
// `preferredPlayer` is the one player to follow whatever the others do, as
// understood by the platform: a bus name on Linux, the id Windows knows the
// application by there. It is for the tools; what the user turns off goes
// through IMediaSource::setIgnoredPlayers.
//
// The clock must outlive the returned source. A null return means the current
// platform has no implementation yet.
[[nodiscard]] std::unique_ptr<core::IMediaSource> createMediaSource(
    const core::IClock& clock, const QString& preferredPlayer = {});

}  // namespace lw::platform
