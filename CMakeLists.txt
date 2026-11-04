cmake_minimum_required(VERSION 3.16)
project(cwallpaper CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(cwallpaper cwallpaper.cpp config.cpp readwrite.cpp colorpallet.cpp changewp.cpp)
add_subdirectory(ui)
add_library(cwallpaper_headers INTERFACE)
target_include_directories(cwallpaper_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cwallpaper PRIVATE cwallpaper_headers) 

target_compile_options(cwallpaper PRIVATE -Wall -Wextra)

