# The desktop app: QML screens plus thin C++ classes that hand them data from
# aria::core and aria::audio. Needs Qt 6.4 or later; Qt 6.8 LTS is the target.
qt_standard_project_setup()

qt_add_executable(aria-desktop
    main.cpp
)

qt_add_qml_module(aria-desktop
    URI AriaDesktop
    VERSION 1.0
    # Same resource path on every Qt version (6.5+ uses it by default).
    RESOURCE_PREFIX /qt/qml
    QML_FILES
        Main.qml
    SOURCES
        PlayerController.hpp PlayerController.cpp
)

target_link_libraries(aria-desktop PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    aria::core
    aria::audio
)

set_target_properties(aria-desktop PROPERTIES
    WIN32_EXECUTABLE TRUE   # a windowed app: no console window on Windows
    OUTPUT_NAME Aria
)

aria_configure_target(aria-desktop ONLY main.cpp PlayerController.cpp)
