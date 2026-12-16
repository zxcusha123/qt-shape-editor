cmake_minimum_required(VERSION 3.16)

project(QtShapeEditor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 5.12 REQUIRED COMPONENTS Core Widgets Sql Test)

add_library(shape_database shape_database.cpp shape_database.h)
target_include_directories(shape_database PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(shape_database PUBLIC Qt5::Core Qt5::Sql)

add_executable(qt_shape_editor WIN32
    main.cpp
    shape_editor.cpp
    shape_editor.h
    shape_graphics_scene.cpp
    shape_graphics_scene.h
    shape_item.cpp
    shape_item.h
    shape_count_delegate.cpp
    shape_count_delegate.h
)
target_link_libraries(qt_shape_editor PRIVATE shape_database Qt5::Widgets)

enable_testing()
add_executable(shape_database_tests tests/shape_database_tests.cpp)
target_link_libraries(shape_database_tests PRIVATE shape_database Qt5::Test)
add_test(NAME shape_database_tests COMMAND shape_database_tests)
set_tests_properties(shape_database_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
