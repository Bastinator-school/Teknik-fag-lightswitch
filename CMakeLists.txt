cmake_minimum_required(VERSION 3.30.5)
project(QT_test)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)


find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Bluetooth
        REQUIRED)

add_executable(QT_test main.cpp
        BluetoothController.h
        BluetoothController.cpp)
target_link_libraries(QT_test
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Bluetooth
)

