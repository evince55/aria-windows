# aria::core: Aria's pure logic (playlists, parsers, library rules).
# Standard C++ only: no Qt, no Win32, no audio. That keeps it fast to test.
add_library(aria_core
    src/m3u.cpp
)
add_library(aria::core ALIAS aria_core)

target_include_directories(aria_core PUBLIC include)
aria_configure_target(aria_core)
