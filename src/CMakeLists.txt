# Module libraries. The dependency direction is strictly one way:
#
#   core        -> (nothing)
#   audio       -> core
#   state       -> core
#   lyrics      -> core
#   classifier  -> core, lyrics
#   notifications -> core, classifier
#   platform    -> core
#   style       -> core
#   artwork     -> (nothing)
#   view        -> core, state, style
#   app         -> everything
#
# `core` and `lyrics` must never include platform headers.

add_subdirectory(core)
add_subdirectory(audio)
add_subdirectory(state)
add_subdirectory(lyrics)
add_subdirectory(classifier)
add_subdirectory(notifications)
add_subdirectory(platform)
add_subdirectory(style)
add_subdirectory(artwork)
add_subdirectory(view)
add_subdirectory(app)
