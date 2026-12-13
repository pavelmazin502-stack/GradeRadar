cmake_minimum_required(VERSION 3.20)
project(GradeRadar LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(GradeRadar
    main.cpp
    window/mainwindow.cpp
    window/cpp_files/report_window.cpp
    window/cpp_files/training_window.cpp
    window/cpp_files/analysis_actions.cpp
    window/cpp_files/forecast_actions.cpp
    window/cpp_files/grade_tables.cpp
    window/cpp_files/group_actions.cpp
    window/cpp_files/group_edit_dialogs.cpp
    window/cpp_files/student_dialogs.cpp
    ../src/cpp_files/analysis.cpp
    ../src/cpp_files/auth.cpp
    ../src/cpp_files/input.cpp
    ../src/cpp_files/regression.cpp
    ../src/cpp_files/storage.cpp
)

target_include_directories(GradeRadar PRIVATE include window/include ../src/include)

target_link_libraries(GradeRadar PRIVATE Qt6::Widgets)
