cmake_minimum_required(VERSION 3.21)

project(HavitControl VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets DBus)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)

qt_add_executable(HavitControl
    src/main.cpp
    src/core/ProfileStore.h
    src/core/ProfileStore.cpp
)

target_link_libraries(HavitControl PRIVATE
    Qt6::Widgets
    PkgConfig::LIBUSB
)

qt_add_executable(HavitControlWindowTracker
    src/windowtracker.cpp
)

target_link_libraries(HavitControlWindowTracker PRIVATE
    Qt6::DBus
)
