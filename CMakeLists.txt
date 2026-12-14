cmake_minimum_required(VERSION 3.16)

project(AdvancedBrowser LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTK REQUIRED gtk+-3.0)
pkg_check_modules(WEBKIT REQUIRED webkit2gtk-4.1)

add_executable(AdvancedBrowser src/main.cpp)

target_include_directories(AdvancedBrowser PRIVATE
    ${GTK_INCLUDE_DIRS}
    ${WEBKIT_INCLUDE_DIRS}
)

target_link_directories(AdvancedBrowser PRIVATE
    ${GTK_LIBRARY_DIRS}
    ${WEBKIT_LIBRARY_DIRS}
)

target_link_libraries(AdvancedBrowser PRIVATE
    ${GTK_LIBRARIES}
    ${WEBKIT_LIBRARIES}
)
