lw_add_test(tst_notification_service
    SOURCES tst_notification_service.cpp
    LIBS lw::core lw::notifications
)

lw_add_test(tst_status_sinks
    SOURCES tst_status_sinks.cpp
    LIBS lw::core lw::notifications
)
