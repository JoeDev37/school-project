cmake_minimum_required(VERSION 3.16)
project(InstructorManagementSystem LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v5.0.0
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(ftxui)
add_executable(instructor_tui main.cpp system.cpp)
target_link_libraries(instructor_tui PRIVATE ftxui::component ftxui::dom ftxui::screen)

option(BUILD_TESTING "Build management system tests" ON)
if(BUILD_TESTING)
  add_executable(ims_tests tests.cpp system.cpp)
  add_custom_target(check
    COMMAND $<TARGET_FILE:ims_tests>
    DEPENDS ims_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Running management system tests")
endif()

# Optional console exercises for the introductory course topics.
add_executable(course_lab course_lab.cpp)
