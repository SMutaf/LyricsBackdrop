#pragma once

#include "core/track_info.h"
#include "notifications/i_status_sink.h"
#include "notifications/notice.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

namespace lw::notifications {

// Holds what the lyrics area on the wallpaper should say.
//
// There are two kinds of thing to show, and the brief distinguishes them: a
// message about something that just happened, which appears and fades, and a
// tag describing the lyrics currently on screen, which stays for as long as
// they do.
//
// It draws nothing. The view reads these two properties and follows them,
// which keeps the wording and the timing testable without a screen.
class WallpaperStatusSink final : public IStatusSink {
    Q_OBJECT

public:
    explicit WallpaperStatusSink(QObject* parent = nullptr);

    [[nodiscard]] NoticeChannel channel() const override;

    void present(const Notice& notice) override;
    void trackChanged(const core::TrackInfo& track) override;

    // A sentence to show briefly, empty when there is nothing to show.
    [[nodiscard]] QString transientMessage() const;

    // Short tags describing the lyrics on screen, such as "not synced".
    [[nodiscard]] QStringList tags() const;

    [[nodiscard]] int transientVisibleMs() const;
    void setTransientVisibleMs(int visibleMs);

signals:
    void transientMessageChanged(const QString& message);
    void tagsChanged(const QStringList& tags);

private:
    void setTransientMessage(const QString& message);

    QTimer m_fadeTimer;
    QString m_transientMessage;
    QStringList m_tags;
};

}  // namespace lw::notifications
