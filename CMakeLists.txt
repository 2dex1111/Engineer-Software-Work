cmake_minimum_required(VERSION 3.16 FATAL_ERROR)

project(TAS VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

if(MSVC)
    add_compile_options(/utf-8 /MP)
endif()
add_compile_definitions(UNICODE _UNICODE)

# 如果调用者未指定 CMAKE_PREFIX_PATH，且本机存在当前课程环境的 Qt 5.14.2，则自动采用。
if((NOT CMAKE_PREFIX_PATH) AND EXISTS "C:/Qt/Qt5.14.2/5.14.2/msvc2017_64")
    set(CMAKE_PREFIX_PATH "C:/Qt/Qt5.14.2/5.14.2/msvc2017_64")
endif()

find_package(Qt5 5.14 REQUIRED COMPONENTS Core Gui Widgets Network Test)

option(TAS_ENABLE_FASTCAE "使用 FastCAE FITKApplication 应用框架" ON)

set(TAS_FASTCAE_ROOT "" CACHE PATH "FastCAE APPRadioss 源码/构建根目录（包含 FITK_Kernel 与 output/bin）")
if(TAS_FASTCAE_ROOT STREQUAL "")
    if(DEFINED ENV{FASTCAE_ROOT} AND
       EXISTS "$ENV{FASTCAE_ROOT}/FITK_Kernel/FITKAppFramework/FITKAppFramework.h")
        set(TAS_FASTCAE_ROOT "$ENV{FASTCAE_ROOT}" CACHE PATH "FastCAE APPRadioss 源码/构建根目录" FORCE)
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../FITK_Apps/APPRadioss/FITK_Kernel/FITKAppFramework/FITKAppFramework.h")
        set(TAS_FASTCAE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../FITK_Apps/APPRadioss"
            CACHE PATH "FastCAE APPRadioss 源码/构建根目录" FORCE)
    endif()
endif()

set(TAS_FASTCAE_BIN_DIR "" CACHE PATH "包含 FITKCore/FITKAppFramework .lib/.dll 的目录")
if(TAS_FASTCAE_BIN_DIR STREQUAL "" AND NOT TAS_FASTCAE_ROOT STREQUAL "")
    set(TAS_FASTCAE_BIN_DIR "${TAS_FASTCAE_ROOT}/output/bin" CACHE PATH "FastCAE 库目录" FORCE)
endif()

if(TAS_ENABLE_FASTCAE)
    if(TAS_FASTCAE_ROOT STREQUAL "" OR
       NOT EXISTS "${TAS_FASTCAE_ROOT}/FITK_Kernel/FITKAppFramework/FITKAppFramework.h")
        message(FATAL_ERROR
            "未找到 FastCAE APPRadioss 源码。请通过 -DTAS_FASTCAE_ROOT=<APPRadioss目录> 或环境变量 FASTCAE_ROOT 指定，"
            "或显式使用 -DTAS_ENABLE_FASTCAE=OFF 构建纯 Qt 开发版。")
    endif()
    if(NOT EXISTS "${TAS_FASTCAE_BIN_DIR}/FITKCore.lib" OR
       NOT EXISTS "${TAS_FASTCAE_BIN_DIR}/FITKAppFramework.lib")
        message(FATAL_ERROR
            "未找到 FastCAE 预编译库：${TAS_FASTCAE_BIN_DIR}/FITKCore.lib 或 FITKAppFramework.lib。"
            "请先构建 APPRadioss 或通过 -DTAS_FASTCAE_BIN_DIR=<目录> 指定。")
    endif()
endif()

# 每个配置输出到独立目录，便于直接运行与部署。
foreach(_cfg Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${_cfg}" _cfg_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_cfg_upper} "${CMAKE_BINARY_DIR}/bin/${_cfg}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${_cfg_upper} "${CMAKE_BINARY_DIR}/bin/${_cfg}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${_cfg_upper} "${CMAKE_BINARY_DIR}/lib/${_cfg}")
endforeach()

include(CTest)

add_subdirectory(SourceCode)

message(STATUS "TAS Qt prefix: ${CMAKE_PREFIX_PATH}")
message(STATUS "TAS FastCAE enabled: ${TAS_ENABLE_FASTCAE}")
message(STATUS "TAS FastCAE root: ${TAS_FASTCAE_ROOT}")
message(STATUS "TAS FastCAE bin: ${TAS_FASTCAE_BIN_DIR}")
