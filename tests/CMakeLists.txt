find_package(Catch2 3 REQUIRED)
include(Catch)

# One test executable per library keeps failures easy to place.
add_executable(aria_core_tests
    core/m3u_tests.cpp
)
target_link_libraries(aria_core_tests PRIVATE aria::core Catch2::Catch2WithMain)
aria_configure_target(aria_core_tests)

# Registers every TEST_CASE with CTest, so `ctest` runs them one by one.
catch_discover_tests(aria_core_tests)
