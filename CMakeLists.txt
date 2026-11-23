# COSC 303 - Build the Hotel Management Simulator desktop app.
cmake_minimum_required(VERSION 3.16)
project(HotelSimulator LANGUAGES CXX)

# Qt 6 uses C++17. Keep the standard explicit so builds are consistent.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find Qt and its Widgets library, which provides our buttons, table, and window.
# Prefer Qt 6, but also accept Qt 5.
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# These are the app's source files. MACOSX_BUNDLE creates a .app on a Mac.
add_executable(HotelSimulator MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    maintenance.cpp
    maintenance.h
    graph.cpp
    graph.h
    simulation.cpp
    simulation.h)

# Give the app access to the Qt headers and library it needs.
target_link_libraries(HotelSimulator PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

# Enable compiler warnings to help catch common mistakes.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    target_compile_options(HotelSimulator PRIVATE -Wall -Wextra -pedantic)
endif()