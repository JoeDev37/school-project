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

include(CTest)
if(BUILD_TESTING)
  add_executable(ims_tests tests.cpp system.cpp)
  add_test(NAME management_system COMMAND ims_tests)
endif()

# Optional console exercises for the introductory course topics.
add_executable(course_lab course_lab.cpp)
