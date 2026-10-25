#pragma once

#include "core/lyrics_result.h"
#include "core/status_event.h"
#include "core/track_info.h"

#include <QObject>
#include <QString>
#include <QtGlobal>

namespace lw::core {

// An asynchronous source of lyrics: the local cache, a web service, or a
// chain composed of several of them.
//
// Every request carries an id chosen by the caller. The id is echoed back in
// the answer so that a late response for a track that is no longer playing
// can be ignored, and so that pending requests can be cancelled when the
// track changes.
class ILyricsProvider : public QObject {
    Q_OBJECT

public:
    explicit ILyricsProvider(QObject* parent = nullptr) : QObject(parent) {}

    // Stable identifier used in logs and in LyricsResult::providerId.
    [[nodiscard]] virtual QString id() const = 0;

    virtual void request(quint64 requestId, const TrackInfo& track) = 0;

    // Cancels a pending request. Cancelling an unknown or already answered
    // request is allowed and does nothing.
    virtual void cancel(quint64 requestId) = 0;

signals:
    // Answer for `requestId`. A result whose found() is false means the
    // provider looked and came up empty, which is a valid answer.
    void resultReady(quint64 requestId, const lw::core::LyricsResult& result);

    // The request could not be answered at all, for example because the
    // network is unavailable. This is not the same as "not found".
    void requestFailed(quint64 requestId, const lw::core::StatusEvent& status);
};

}  // namespace lw::core
