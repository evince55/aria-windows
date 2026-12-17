# Shared compiler settings for Aria's own targets.
#
# Call aria_configure_target(<target>) on every target we write ourselves.
# Third-party code (miniaudio, Catch2, Qt) is NOT run through this, so its
# warnings never break our build.

if(MSVC)
    # Warnings-as-errors in Debug only would hide problems until release, so
    # it applies to every configuration.
    set(ARIA_WARNING_FLAGS
        /W4             # high warning level
        /WX             # warnings are errors
        /permissive-    # standard-conforming mode
        /utf-8          # source and execution charset are UTF-8
        /Zc:__cplusplus # report the real C++ version in __cplusplus
        /external:W0    # silence headers included as SYSTEM
    )
else()
    set(ARIA_WARNING_FLAGS
        -Wall -Wextra -Wpedantic
        -Wshadow            # a local hides another variable
        -Wconversion        # implicit narrowing (double -> int, etc.)
        -Wsign-conversion   # implicit signed <-> unsigned
        -Werror
    )
endif()

if(ARIA_SANITIZE)
    if(MSVC)
        # MSVC's AddressSanitizer can't be combined with the /RTC1 runtime
        # checks CMake adds to Debug builds by default.
        foreach(lang C CXX)
            string(REPLACE "/RTC1" "" CMAKE_${lang}_FLAGS_DEBUG "${CMAKE_${lang}_FLAGS_DEBUG}")
        endforeach()
        add_compile_options(/fsanitize=address)
        # Libraries from vcpkg are built without ASan; turning off the STL's
        # container annotations lets them link with code that has it.
        add_compile_definitions(_DISABLE_VECTOR_ANNOTATION _DISABLE_STRING_ANNOTATION)
    else()
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# aria_configure_target(<target> [ONLY <file>...])
#
# Applies the warning flags to every source of <target>, or with ONLY, to just
# the listed files. Qt targets use ONLY: Qt generates code into them (moc,
# compiled QML) that we don't control and that doesn't meet these flags.
function(aria_configure_target target)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "" "ONLY")
    if(ARG_ONLY)
        set_property(SOURCE ${ARG_ONLY} TARGET_DIRECTORY ${target}
            APPEND PROPERTY COMPILE_OPTIONS ${ARIA_WARNING_FLAGS})
    else()
        target_compile_options(${target} PRIVATE ${ARIA_WARNING_FLAGS})
    endif()
    if(WIN32)
        # Use the wide-character (UTF-16) Win32 API, and keep <windows.h>
        # from defining min/max macros that break std::min/std::max.
        target_compile_definitions(${target} PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
endfunction()
