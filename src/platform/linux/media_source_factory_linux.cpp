#include "platform/media_source_factory.h"

#include <QtGlobal>

#include <memory>

namespace lw::platform {

std::unique_ptr<core::IMediaSource> createMediaSource(const core::IClock& clock) {
    // The MPRIS implementation is not written yet. Returning nothing lets the
    // debug tool and the application report the gap instead of crashing.
    Q_UNUSED(clock)
    return nullptr;
}

}  // namespace lw::platform
