cmake_minimum_required(VERSION 3.16)

project(qtpad VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_executable(qtpad
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/virtualxboxcontroller.cpp
    src/virtualxboxcontroller.h
    src/controllerstate.cpp
    src/controllerstate.h
    src/widgets/analogstickwidget.cpp
    src/widgets/analogstickwidget.h
    src/widgets/controllerbuttonwidget.cpp
    src/widgets/controllerbuttonwidget.h
    src/widgets/triggerwidget.cpp
    src/widgets/triggerwidget.h
    src/widgets/dpadwidget.cpp
    src/widgets/dpadwidget.h
    src/widgets/xboxcontrollerwidget.cpp
    src/widgets/xboxcontrollerwidget.h
)

target_include_directories(qtpad PRIVATE src)

target_link_libraries(qtpad PRIVATE Qt5::Widgets)

target_compile_options(qtpad PRIVATE -Wall -Wextra -Wpedantic)
