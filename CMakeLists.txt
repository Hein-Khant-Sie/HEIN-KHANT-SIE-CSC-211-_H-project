cmake_minimum_required(VERSION 3.16)
project(CSCInstructorHistory VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

add_executable(CSCInstructorHistory
    main.cpp
    mainwindow.h
    mainwindow.cpp
    coursesection.h
    database.h database.cpp
    schedulepreview.h schedulepreview.cpp
)

target_link_libraries(CSCInstructorHistory PRIVATE Qt6::Widgets Qt6::Sql)

set_target_properties(CSCInstructorHistory PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)
