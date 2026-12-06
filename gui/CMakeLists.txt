cmake_minimum_required(VERSION 3.20)
project(GradeRadar LANGUAGES CXX)

# Выберем стандарт
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(GradeRadar main.cpp window/mainwindow.cpp ../src/cpp_files/analysis.cpp ../src/cpp_files/input.cpp ../src/cpp_files/regression.cpp ../src/cpp_files/storage.cpp)

target_sources(GradeRadar PRIVATE ../src/cpp_files/auth.cpp)

target_include_directories(GradeRadar PRIVATE ../src/include)
target_link_libraries(GradeRadar PRIVATE Qt6::Widgets)