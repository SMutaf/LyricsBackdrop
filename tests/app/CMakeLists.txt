lw_add_test(tst_settings
    SOURCES tst_settings.cpp
    LIBS lw::app
)

# Claims real socket names, writes real log files and touches the real login
# entry, putting it back as it was. Those are the parts that can only be
# wrong against a real system.
lw_add_test(tst_app_services
    SOURCES tst_app_services.cpp
    LIBS lw::app lw::platform
)
