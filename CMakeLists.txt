cmake_minimum_required(VERSION 3.16)
project(RubiksCubeRecognition VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui)

add_library(rubiks_cube_core src/core.cpp)
target_include_directories(rubiks_cube_core PUBLIC include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(rubiks_cube_core PUBLIC ${OpenCV_LIBS})

add_executable(rubiks_cube_recognition src/main.cpp)
target_link_libraries(rubiks_cube_recognition PRIVATE rubiks_cube_core)

include(CTest)
if(BUILD_TESTING)
  add_executable(rubiks_cube_tests tests/test_core.cpp)
  target_link_libraries(rubiks_cube_tests PRIVATE rubiks_cube_core)
  add_test(NAME rubiks_cube_tests COMMAND rubiks_cube_tests)
endif()
