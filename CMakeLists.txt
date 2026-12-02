cmake_minimum_required(VERSION 3.16)
project(cwallpaper CXX)
include(ExternalProject)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(cwallpaper cwallpaper.cpp config.cpp readwrite.cpp colorpallet.cpp changewp.cpp ui/cwallui.cpp)
add_subdirectory(ui)
add_library(cwallpaper_headers INTERFACE)
find_package(Qt6 REQUIRED COMPONENTS Core Gui GuiPrivate Widgets WaylandClient)
find_package(LayerShellQt REQUIRED)

target_link_libraries(cwallpaper PUBLIC 
    Qt6::Core 
    Qt6::Gui 
    Qt6::Widgets 
    Qt6::WaylandClient
    Qt6::GuiPrivate
    cwallpaper_headers
    LayerShellQt::Interface
)
target_include_directories(cwallpaper_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cwallpaper PRIVATE cwallpaper_headers) 

target_compile_options(cwallpaper PRIVATE -Wall -Wextra)

