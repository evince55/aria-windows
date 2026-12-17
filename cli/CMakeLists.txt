add_executable(aria-cli main.cpp)
target_link_libraries(aria-cli PRIVATE aria::audio)
aria_configure_target(aria-cli)
