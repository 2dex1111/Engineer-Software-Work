cmake_minimum_required(VERSION 3.16)
project(TASMember3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt5 5.14 REQUIRED COMPONENTS Core Gui Widgets)
add_subdirectory(../Common TASCore)
add_library(TASParameter STATIC
    MaterialPage.cpp MaterialPage.h
    ParameterDocument.cpp ParameterDocument.h
    ParameterValidation.h
)
target_link_libraries(TASParameter PUBLIC TASCore Qt5::Widgets)
add_executable(TASMember3 WIN32 main.cpp)
target_link_libraries(TASMember3 PRIVATE TASParameter)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt5 5.14 REQUIRED COMPONENTS Test)
    add_executable(MaterialTests ../Tests/MaterialTests.cpp)
    target_link_libraries(MaterialTests PRIVATE TASParameter Qt5::Test)
    target_compile_definitions(MaterialTests PRIVATE TAS_SAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../Models")
    add_test(NAME MaterialTests COMMAND MaterialTests)
    set_tests_properties(MaterialTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 45)
endif()
