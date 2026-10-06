cmake_minimum_required(VERSION 3.16)
project(cwallpaper CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(cwallpaper cwallpaper.cpp config.cpp readwrite.cpp colorpallet.cpp changewp.cpp)

target_compile_options(cwallpaper PRIVATE -Wall -Wextra)
