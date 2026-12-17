cmake_minimum_required(VERSION 3.25)

project(AriaDesktop
    VERSION 0.1.0
    DESCRIPTION "Aria for Windows: a music player for music you already own"
    LANGUAGES C CXX)

# C++23 for std::expected. MSVC (VS 2022 17.3+) and GCC 13+ both ship it.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ARIA_BUILD_APP   "Build the Qt Quick desktop app (needs Qt 6.4+)" ON)
option(ARIA_BUILD_TESTS "Build the unit tests (needs Catch2 from vcpkg)"  ON)
option(ARIA_SANITIZE    "Build with AddressSanitizer (+ UBSan off MSVC)"  OFF)

include(cmake/CompilerOptions.cmake)

# Third-party code we compile ourselves (miniaudio's implementation).
add_subdirectory(third_party)

# Plain C++ libraries: no Qt below this line.
add_subdirectory(core)    # library, playlists, parsers: pure logic
add_subdirectory(audio)   # playback engine and (later) the EQ

add_subdirectory(cli)     # aria-cli: play a file from the terminal

if(ARIA_BUILD_APP)
    find_package(Qt6 6.4 QUIET COMPONENTS Quick QuickControls2)
    if(Qt6_FOUND)
        add_subdirectory(app)
    else()
        message(WARNING
            "Qt 6 not found, so the desktop app is skipped. Install Qt 6 and "
            "set CMAKE_PREFIX_PATH to it (see README), or pass "
            "-DARIA_BUILD_APP=OFF to silence this.")
    endif()
endif()

if(ARIA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
