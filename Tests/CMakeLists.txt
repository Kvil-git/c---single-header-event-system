enable_testing()

# gtest
find_package(GTest REQUIRED)


# Create test executable
add_executable(
  EventControllerTests
  EventControllerTests.cpp
)

# Link with gtest
target_link_libraries(
  EventControllerTests
  GTest::gtest_main
)

add_test(
  NAME EventControllerTests
  COMMAND EventControllerTests
)

# Add timeout to tests (5 seconds)
set_tests_properties(EventControllerTests PROPERTIES TIMEOUT 5)