#include "core/composite_offset_provider.h"

namespace lw::core {

CompositeOffsetProvider::CompositeOffsetProvider(QObject* parent) : IOffsetProvider(parent) {}

void CompositeOffsetProvider::addProvider(IOffsetProvider* provider) {
    if (provider == nullptr || provider == this || m_providers.contains(provider)) {
        return;
    }

    m_providers.append(provider);

    connect(provider, &IOffsetProvider::offsetChanged, this, &IOffsetProvider::offsetChanged);

    // A provider that goes away must not leave a dangling pointer behind.
    connect(provider, &QObject::destroyed, this, [this, provider] { removeProvider(provider); });

    emit offsetChanged();
}

void CompositeOffsetProvider::removeProvider(IOffsetProvider* provider) {
    if (provider == nullptr || m_providers.removeAll(provider) == 0) {
        return;
    }

    disconnect(provider, nullptr, this, nullptr);
    emit offsetChanged();
}

int CompositeOffsetProvider::providerCount() const {
    return static_cast<int>(m_providers.size());
}

qint64 CompositeOffsetProvider::offsetMsFor(const TrackInfo& track) const {
    qint64 total = 0;
    for (const IOffsetProvider* provider : m_providers) {
        total += provider->offsetMsFor(track);
    }
    return total;
}

}  // namespace lw::core
