# aria::audio: playback through miniaudio. Later: the EQ node graph.
add_library(aria_audio
    src/player.cpp
)
add_library(aria::audio ALIAS aria_audio)

target_include_directories(aria_audio PUBLIC include)
# PRIVATE: code using aria::audio never sees miniaudio.h, only player.hpp.
target_link_libraries(aria_audio PRIVATE aria::miniaudio)
aria_configure_target(aria_audio)
