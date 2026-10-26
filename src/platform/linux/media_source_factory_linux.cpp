#include "platform/linux/mpris_media_source.h"
#include "platform/media_source_factory.h"

#include <memory>

namespace lw::platform {

std::unique_ptr<core::IMediaSource> createMediaSource(const core::IClock& clock,
                                                      const QString& preferredPlayer) {
    auto source = std::make_unique<MprisMediaSource>(clock);
    if (!preferredPlayer.isEmpty()) {
        source->setPreferredPlayer(preferredPlayer);
    }
    return source;
}

}  // namespace lw::platform
