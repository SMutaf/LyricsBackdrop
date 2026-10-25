# Lyrics state stream contract plus its in-process and IPC transports.
lw_add_module(state
    SOURCES
        placeholder.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Network
        lw::core
)
