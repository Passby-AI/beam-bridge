# BridgeCore solver library + console self-tests.
# Requires CMake >= 3.16 and Eigen 3.4 headers. Pass -DBRIDGE_EIGEN_INCLUDE=<dir>,
# where <dir> directly contains Eigen/Core. Example MSVC build:
#   cmake -S bridge-core -B bridge-core/build -A x64 -DBRIDGE_EIGEN_INCLUDE="<path-to-eigen>"
#   cmake --build bridge-core/build --config Release
#   bridge-core/build/Release/solver_tests.exe
cmake_minimum_required(VERSION 3.16)
project(BridgeCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8 /W4)
endif()

set(BRIDGE_EIGEN_INCLUDE "" CACHE PATH "Eigen 3.4 directory containing Eigen/Core")
if(NOT BRIDGE_EIGEN_INCLUDE OR NOT EXISTS "${BRIDGE_EIGEN_INCLUDE}/Eigen/Core"
   OR IS_DIRECTORY "${BRIDGE_EIGEN_INCLUDE}/Eigen/Core")
  message(FATAL_ERROR
    "Invalid BRIDGE_EIGEN_INCLUDE='${BRIDGE_EIGEN_INCLUDE}'. "
    "Set it to the Eigen 3.4 directory containing Eigen/Core and rerun:\n"
    "  cmake -S \"${CMAKE_SOURCE_DIR}\" -B \"${CMAKE_BINARY_DIR}\" "
    "-DBRIDGE_EIGEN_INCLUDE=<path-to-eigen>")
endif()

add_library(BridgeCore STATIC
  src/solver/BeamSolver.cpp
  src/solver/BridgeModel.cpp
  src/solver/BridgeSection.cpp
)
target_include_directories(BridgeCore PUBLIC "${BRIDGE_EIGEN_INCLUDE}" src/solver)
target_include_directories(BridgeCore PRIVATE "${BRIDGE_EIGEN_INCLUDE}")

add_executable(solver_tests tests/solver_tests.cpp)
target_link_libraries(solver_tests PRIVATE BridgeCore)
enable_testing()
add_test(NAME solver_tests COMMAND solver_tests)
