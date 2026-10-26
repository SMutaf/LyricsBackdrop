# Lyrics state stream contract plus its in-process and IPC transports.
#
# This is the whole contract between the application and the view. Nothing
# here knows what produced the state, and nothing in the view knows what
# carried it.
lw_add_module(state
    SOURCES
        lyrics_state.h
        i_lyrics_state_source.h
        lyrics_state_publisher.h
        lyrics_state_publisher.cpp
        state_message.h
        state_message.cpp
        in_process_state_source.h
        in_process_state_source.cpp
        local_socket_state_server.h
        local_socket_state_server.cpp
        local_socket_state_source.h
        local_socket_state_source.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Network
        lw::core
)
