cmake_minimum_required(VERSION 3.16)
project(BridgeProjectIO LANGUAGES CXX)

# Standalone C++17 JSON IO for .bridge.json; no Qt, no third-party JSON library.
# Reuses Bridge::Project / Bridge::ErrorCode from bridge-core/src/solver/BridgeTypes.h.
if(NOT TARGET BridgeCore)
  add_subdirectory(../bridge-core bridge-core)
  target_compile_features(BridgeCore PUBLIC cxx_std_17)
endif()

add_library(BridgeProjectIO STATIC
  src/Json.cpp
  src/Sha256.cpp
  src/BridgeModelIO.cpp
)
target_compile_features(BridgeProjectIO PUBLIC cxx_std_17)
target_include_directories(BridgeProjectIO PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_SOURCE_DIR}/../bridge-core/src/solver
)
if(MSVC)
  target_compile_options(BridgeProjectIO PRIVATE /utf-8 /W4)
endif()
target_link_libraries(BridgeProjectIO PUBLIC BridgeCore)

# Optional Qt adapter used by the main window (Li Yan, ui role).
# Off by default so the pure C++ library and tests build without Qt installed.
option(BRIDGE_WITH_QT "Build Qt project controller for the main window" OFF)
if(BRIDGE_WITH_QT)
  find_package(Qt5 5.14 REQUIRED COMPONENTS Core)
  add_library(BridgeProjectController STATIC
    qt/BridgeProjectController.h
    qt/BridgeProjectController.cpp
  )
  set_target_properties(BridgeProjectController PROPERTIES AUTOMOC ON)
  target_compile_features(BridgeProjectController PUBLIC cxx_std_17)
  target_include_directories(BridgeProjectController PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/qt)
  if(MSVC)
    target_compile_options(BridgeProjectController PRIVATE /utf-8 /W4)
  endif()
  target_link_libraries(BridgeProjectController PUBLIC BridgeProjectIO Qt5::Core)
endif()

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  include(CTest)
  if(BUILD_TESTING)
    add_executable(project_io_tests tests/project_io_tests.cpp)
    target_link_libraries(project_io_tests PRIVATE BridgeProjectIO)
    add_test(NAME project_io_tests COMMAND project_io_tests)
  endif()
endif()
