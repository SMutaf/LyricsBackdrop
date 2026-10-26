#include "platform/media_source_factory.h"
#include "platform/windows/windows_media_source.h"

#include <QtGlobal>

#include <memory>

namespace lw::platform {

std::unique_ptr<core::IMediaSource> createMediaSource(const core::IClock& clock,
                                                      const QString& preferredPlayer) {
    // Windows decides which media session is current, so there is nothing to
    // choose here.
    Q_UNUSED(preferredPlayer)
    return std::make_unique<WindowsMediaSource>(clock);
}

}  // namespace lw::platform
