cmake_minimum_required(VERSION 3.16)
project(cwallui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON) # Required for Qt events/signals

# Locate the dependencies
find_package(Qt6 REQUIRED COMPONENTS Core Gui GuiPrivate Widgets WaylandClient)
find_package(LayerShellQt REQUIRED)

# Create the static library target
add_executable(cwallui cwallui.h cwallui.cpp main.cpp ../readwrite.cpp ../config.cpp ../changewp.cpp ../colorpallet.cpp)

# Bind the Qt libraries to your sub-project target
target_link_libraries(cwallui PUBLIC 
    Qt6::Core 
    Qt6::Gui 
    Qt6::Widgets 
    Qt6::WaylandClient
    Qt6::GuiPrivate
    cwallpaper_headers
    LayerShellQt::Interface
)

# Export this sub-project's folder path so cwallpaper can find "ShellWindow.h"
target_include_directories(cwallui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
