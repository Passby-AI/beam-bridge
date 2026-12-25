# BridgeCore solver library + console self-tests.
# Requires CMake >= 3.16 and Eigen 3.4 headers (default path is the course FastCAE bundle;
# override with -DBRIDGE_EIGEN_INCLUDE=<dir>). Example MSVC build:
#   cmake -S bridge-core -B bridge-core/build -A x64 -DBRIDGE_EIGEN_INCLUDE="E:/FastCAE/FastCAECodeBase/FITK_Apps/APPFlow/Tools/Win64/Eigen/include"
#   cmake --build bridge-core/build --config Release
#   bridge-core/build/Release/solver_tests.exe
cmake_minimum_required(VERSION 3.16)
project(BridgeCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8 /W4)
endif()

set(BRIDGE_EIGEN_INCLUDE "E:/FastCAE/FastCAECodeBase/FITK_Apps/APPFlow/Tools/Win64/Eigen/include" CACHE PATH "Eigen 3 include directory")
if(NOT EXISTS "${BRIDGE_EIGEN_INCLUDE}/Eigen/Core")
  message(FATAL_ERROR "Eigen headers not found in ${BRIDGE_EIGEN_INCLUDE}")
endif()

add_library(BridgeCore STATIC
  src/solver/BeamSolver.cpp
  src/solver/BridgeModel.cpp
  src/solver/BridgeSection.cpp
)
target_include_directories(BridgeCore PUBLIC "${BRIDGE_EIGEN_INCLUDE}" src/solver)
target_include_directories(BridgeCore PRIVATE "${BRIDGE_EIGEN_INCLUDE}")

add_library(BridgeVisualization STATIC
  src/visualization/BridgeScene.cpp
)
target_link_libraries(BridgeVisualization PUBLIC BridgeCore)
target_include_directories(BridgeVisualization PUBLIC src/visualization)

add_executable(solver_tests tests/solver_tests.cpp)
target_link_libraries(solver_tests PRIVATE BridgeCore BridgeVisualization)
enable_testing()
add_test(NAME solver_tests COMMAND solver_tests)
