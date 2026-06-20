cmake_minimum_required(VERSION 3.16)
project(FPURecurrence VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig)
pkg_check_modules(SFML REQUIRED sfml-graphics sfml-window sfml-system)

add_executable(fpu main.cpp)
target_include_directories(fpu PRIVATE ${SFML_INCLUDE_DIRS})
target_link_libraries(fpu ${SFML_LIBRARIES})
pkg_get_variable(SFML_PREFIX sfml-graphics prefix)
