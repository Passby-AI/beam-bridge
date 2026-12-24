cmake_minimum_required(VERSION 3.16)
project(BeamBridge LANGUAGES CXX)

# CTest starts discovery at the build root. The module registers solver_tests.
enable_testing()
add_subdirectory(bridge-core)

# The standalone module sets C++11. Its public structs use default member
# initializers and the tests aggregate-initialize them, which requires C++14+.
target_compile_features(BridgeCore PUBLIC cxx_std_17)
