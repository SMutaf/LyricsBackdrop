#pragma once

#include "core/track_info.h"
#include "notifications/i_status_sink.h"
#include "notifications/notice.h"

#include <QObject>
#include <QString>

namespace lw::notifications {

// Composes the tray icon's tooltip: what is playing, and the latest thing
// worth saying about it.
//
// It owns no icon. The tray icon belongs to the application layer, which sets
// whatever this reports; keeping the text separate from the icon is what lets
// the wording be tested without a desktop.
class TrayStatusSink final : public IStatusSink {
    Q_OBJECT

public:
    explicit TrayStatusSink(QObject* parent = nullptr);

    [[nodiscard]] NoticeChannel channel() const override;

    void present(const Notice& notice) override;
    void trackChanged(const core::TrackInfo& track) override;

    [[nodiscard]] QString tooltip() const;

signals:
    void tooltipChanged(const QString& tooltip);

private:
    void rebuild();

    core::TrackInfo m_track;
    QString m_statusText;
    QString m_tooltip;
};

}  // namespace lw::notifications
