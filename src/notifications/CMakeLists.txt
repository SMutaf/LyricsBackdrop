# Notification service and its sinks.
#
# It depends on classifier because the rule for interrupting the user is
# written in terms of the classifier's verdict: only a track known to be music
# earns a notification.
lw_add_module(notifications
    SOURCES
        notice.h
        i_status_sink.h
        status_notices.h
        status_notices.cpp
        notification_service.h
        notification_service.cpp
        tray_status_sink.h
        tray_status_sink.cpp
        wallpaper_status_sink.h
        wallpaper_status_sink.cpp
    PUBLIC_LIBS
        Qt6::Core
        lw::core
        lw::classifier
)
