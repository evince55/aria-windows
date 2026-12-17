# miniaudio ships as a single header. vcpkg installs that header; exactly one
# source file in the program must compile its implementation, and that file
# lives here, outside our warning flags.
find_path(MINIAUDIO_INCLUDE_DIR miniaudio.h REQUIRED)

add_library(aria_miniaudio STATIC miniaudio.c)
add_library(aria::miniaudio ALIAS aria_miniaudio)

# SYSTEM: warnings from inside miniaudio.h don't count against our code.
target_include_directories(aria_miniaudio SYSTEM PUBLIC ${MINIAUDIO_INCLUDE_DIR})

# Leave out what Aria doesn't use. Playback, decoding and the node graph stay.
target_compile_definitions(aria_miniaudio PUBLIC
    MA_NO_GENERATION    # tone/noise generators
    MA_NO_ENCODING)     # writing audio files

if(UNIX AND NOT APPLE)
    # Linux builds exist for CI and development only. JACK is a pro-audio
    # server nobody needs here, and its library leaks at load time, which
    # LeakSanitizer reports as a failure.
    target_compile_definitions(aria_miniaudio PUBLIC MA_NO_JACK)
    find_package(Threads REQUIRED)
    target_link_libraries(aria_miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS} m)
endif()
