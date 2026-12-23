#include "platform/media_source_factory.h"
#include "platform/windows/windows_media_source.h"

#include <memory>

namespace lw::platform {

std::unique_ptr<core::IMediaSource> createMediaSource(const core::IClock& clock,
                                                      const QString& preferredPlayer) {
    auto source = std::make_unique<WindowsMediaSource>(clock);
    if (!preferredPlayer.isEmpty()) {
        source->setPreferredPlayer(preferredPlayer);
    }
    return source;
}

}  // namespace lw::platform
