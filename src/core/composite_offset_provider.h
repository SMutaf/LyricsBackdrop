#pragma once

#include "core/i_offset_provider.h"

#include <QList>
#include <QObject>
#include <QtGlobal>

namespace lw::core {

// Adds up the offsets of several providers and reports a change whenever any
// of them changes.
//
// This is what keeps the sync engine out of the offset question entirely: a
// per-track correction, or an automatic estimator derived from the system
// audio output, is added here and nothing else in the application has to know
// that it exists.
class CompositeOffsetProvider final : public IOffsetProvider {
    Q_OBJECT

public:
    explicit CompositeOffsetProvider(QObject* parent = nullptr);

    // The composite observes the providers and does not own them; they are
    // created and kept alive by the composition root. Adding the same
    // provider twice, or a null pointer, does nothing.
    void addProvider(IOffsetProvider* provider);
    void removeProvider(IOffsetProvider* provider);

    [[nodiscard]] int providerCount() const;

    [[nodiscard]] qint64 offsetMsFor(const TrackInfo& track) const override;

private:
    QList<IOffsetProvider*> m_providers;
};

}  // namespace lw::core
