cmake_minimum_required(VERSION 3.16)
project(chapri-shell VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg)
find_package(X11 REQUIRED)

add_executable(chapri-shell
    src/main.cpp
    src/X11Helper.cpp
    src/SysInfo.cpp
    src/Icons.cpp
    src/WallpaperRenderer.cpp
    src/GlassRenderer.cpp
    src/GlassWindow.cpp
    src/Apps.cpp
    src/ShellPanels.cpp
)

target_include_directories(chapri-shell PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${X11_INCLUDE_DIR}
)

target_link_libraries(chapri-shell PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Svg
    ${X11_LIBRARIES}
    util
)

install(TARGETS chapri-shell RUNTIME DESTINATION bin)
