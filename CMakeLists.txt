cmake_minimum_required(VERSION 4.3)
project(sctl)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(FTXUI_BUILD_MODULES ON)
set(FTXUI_ENABLE_INSTALL OFF)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/third_party/ftxui")

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/third_party/glaze")

add_executable(sctl)
target_link_libraries(sctl PRIVATE ftxui::modules glaze::glaze fwpuclnt ws2_32)
target_sources(sctl PRIVATE
  FILE_SET CXX_MODULES
  FILES
    "src/screens/add_filter.cppm"
    "src/screens/config.cppm"
    "src/screens/profile_settings.cppm"
    "src/screens/select_profile.cppm"
    "src/wfp/filter.cppm"
    "src/wfp/profile.cppm"
    "src/wfp/session.cppm"
    "src/wfp/utils.cppm"
    "src/widgets/scrollable_menu.cppm"
    "src/main.cppm"
    "src/screens.cppm"
    "src/wfp.cppm"
  PRIVATE
    "src/screens/add_filter.cpp"
    "src/screens/profile_settings.cpp"
    "src/screens/select_profile.cpp"
    "src/wfp/filter.cpp"
    "src/wfp/profile.cpp"
    "src/wfp/session.cpp"
)
