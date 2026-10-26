#include "platform/media_source_factory.h"
#include "platform/windows/windows_media_source.h"

#include <memory>

namespace lw::platform {

std::unique_ptr<core::IMediaSource> createMediaSource(const core::IClock& clock) {
    return std::make_unique<WindowsMediaSource>(clock);
}

}  // namespace lw::platform
