lw_add_test(tst_state_message
    SOURCES tst_state_message.cpp
    LIBS lw::core lw::state
)

# This one opens a real local socket and talks to itself across it, so the
# framing, the snapshot and the reconnecting are exercised rather than
# simulated.
lw_add_test(tst_state_transports
    SOURCES tst_state_transports.cpp
    LIBS lw::core lw::state
)
