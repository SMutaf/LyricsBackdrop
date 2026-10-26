#pragma once

#include "core/i_offset_provider.h"

#include <QObject>
#include <QtGlobal>

namespace lw::core {

// The offset the user set in settings, applied to every track alike.
//
// This is the only offset source for now. An automatic estimator, or a
// correction remembered per track, becomes another provider next to this one
// rather than a change to it; see CompositeOffsetProvider.
class ManualOffsetProvider final : public IOffsetProvider {
    Q_OBJECT

public:
    explicit ManualOffsetProvider(qint64 offsetMs = 0, QObject* parent = nullptr);

    [[nodiscard]] qint64 offsetMs() const;
    void setOffsetMs(qint64 offsetMs);

    [[nodiscard]] qint64 offsetMsFor(const TrackInfo& track) const override;

private:
    qint64 m_offsetMs;
};

}  // namespace lw::core
