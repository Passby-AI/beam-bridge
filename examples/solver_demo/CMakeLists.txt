cmake_minimum_required(VERSION 3.16)
project(BeamBridgeSolverDemo LANGUAGES CXX)

if(NOT TARGET BridgeCore)
  add_subdirectory(../../bridge-core bridge-core EXCLUDE_FROM_ALL)
endif()

add_executable(solver_demo main.cpp)
target_compile_features(solver_demo PRIVATE cxx_std_11)
target_link_libraries(solver_demo PRIVATE BridgeCore)
