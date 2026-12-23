cmake_minimum_required(VERSION 3.21)

project(xdg-desktop-portal-glacier
    VERSION 0.1.0
    DESCRIPTION "xdg-desktop-portal backend for the Glacier UX"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core DBus Gui Qml Quick)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MLITE6 REQUIRED IMPORTED_TARGET mlite6)

qt_standard_project_setup(REQUIRES 6.8)

option(BUILD_TESTS "Build the tests" OFF)

add_subdirectory(src)
add_subdirectory(data)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
