cmake_minimum_required(VERSION 3.16)
project(BridgeUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 COMPONENTS Widgets QUIET)
if(NOT Qt5_FOUND)
    message(FATAL_ERROR
        "未找到 Qt5 Widgets。请通过 -DCMAKE_PREFIX_PATH=<Qt5目录> 或环境变量 CMAKE_PREFIX_PATH 指定 Qt5 安装路径。\n"
        "示例: cmake -S bridge-ui -B build/bridge-ui -G \"Visual Studio 17 2022\" -A x64 "
        "-DCMAKE_PREFIX_PATH=\"C:/Qt/5.14.2/msvc2017_64\""
    )
endif()

add_library(BridgeUILib STATIC
    src/ProjectDocument.h
    src/ProjectDocument.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/widgets/ProjectTreeWidget.h
    src/widgets/ProjectTreeWidget.cpp
    src/widgets/PropertyPanel.h
    src/widgets/PropertyPanel.cpp
    src/widgets/CentralWorkspace.h
    src/widgets/CentralWorkspace.cpp
    src/widgets/OutputConsole.h
    src/widgets/OutputConsole.cpp
)

target_include_directories(BridgeUILib PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(BridgeUILib PUBLIC
    Qt5::Widgets
)

if(MSVC)
    target_compile_options(BridgeUILib PRIVATE /utf-8 /W4)
else()
    target_compile_options(BridgeUILib PRIVATE -Wall -Wextra)
endif()

add_executable(BeamBridge WIN32
    src/main.cpp
)
target_link_libraries(BeamBridge PRIVATE BridgeUILib)
if(MSVC)
    target_compile_options(BeamBridge PRIVATE /utf-8 /W4)
endif()

option(BRIDGE_UI_BUILD_TESTS "Build Qt Test suite for BridgeUI" ON)
if(BRIDGE_UI_BUILD_TESTS)
    find_package(Qt5 COMPONENTS Test QUIET)
    if(Qt5Test_FOUND)
        enable_testing()
        add_executable(bridge_ui_tests
            tests/MainWindowTests.cpp
        )
        target_link_libraries(bridge_ui_tests PRIVATE
            BridgeUILib
            Qt5::Test
        )
        if(MSVC)
            target_compile_options(bridge_ui_tests PRIVATE /utf-8 /W4)
        endif()
        add_test(NAME bridge_ui_tests COMMAND bridge_ui_tests)
        set_tests_properties(bridge_ui_tests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        )
    else()
        message(WARNING "Qt5::Test 未找到，跳过 bridge_ui_tests 构建。")
    endif()
endif()
