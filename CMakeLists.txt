cmake_minimum_required(VERSION 3.20)
project(VisionPostProcess VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# === ONNX Runtime 支持（可选） ===
option(BUILD_ONNX "Enable ONNX Runtime support" OFF)

if(BUILD_ONNX)
    # 方式1: 尝试 find_package (CMake config)
    find_package(onnxruntime CONFIG QUIET)
    
    if(NOT onnxruntime_FOUND)
        # 方式2: 查找系统安装的onnxruntime（如Homebrew）
        find_path(ONNXRUNTIME_INCLUDE_DIR
            NAMES onnxruntime_cxx_api.h
            PATHS /opt/homebrew/include /usr/local/include /usr/include
            PATH_SUFFIXES onnxruntime
        )
        find_library(ONNXRUNTIME_LIB
            NAMES onnxruntime
            PATHS /opt/homebrew/lib /usr/local/lib /usr/lib
        )
        if(ONNXRUNTIME_INCLUDE_DIR AND ONNXRUNTIME_LIB)
            set(onnxruntime_FOUND TRUE)
            message(STATUS "Found ONNX Runtime (system): ${ONNXRUNTIME_LIB}")
        endif()
    endif()

    if(onnxruntime_FOUND)
        set(BUILD_ONNX_ENABLE ON)
        message(STATUS "BUILD_ONNX=ON - ONNX Runtime support enabled (system)")
    else()
        # 方式3: 下载预编译包
        message(STATUS "ONNX Runtime not found locally, attempting download...")
        include(FetchContent)
        
        if(APPLE)
            if(CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
                set(ORT_URL "https://github.com/microsoft/onnxruntime/releases/download/v1.18.0/onnxruntime-osx-arm64-1.18.0.tgz")
            else()
                set(ORT_URL "https://github.com/microsoft/onnxruntime/releases/download/v1.18.0/onnxruntime-osx-x86_64-1.18.0.tgz")
            endif()
        elseif(WIN32)
            set(ORT_URL "https://github.com/microsoft/onnxruntime/releases/download/v1.18.0/onnxruntime-win-x64-1.18.0.zip")
        else()
            set(ORT_URL "https://github.com/microsoft/onnxruntime/releases/download/v1.18.0/onnxruntime-linux-x64-1.18.0.tgz")
        endif()

        FetchContent_Declare(onnxruntime URL ${ORT_URL})
        FetchContent_GetProperties(onnxruntime)
        if(NOT onnxruntime_POPULATED)
            FetchContent_Populate(onnxruntime)
        endif()

        # tgz可能解压到子目录或直接到根，自动检测
        if(EXISTS "${onnxruntime_SOURCE_DIR}/include/onnxruntime_cxx_api.h")
            set(ONNXRUNTIME_INCLUDE_DIR "${onnxruntime_SOURCE_DIR}/include" CACHE PATH "" FORCE)
            set(ONNXRUNTIME_LIB_DIR "${onnxruntime_SOURCE_DIR}/lib" CACHE PATH "" FORCE)
        else()
            # 查找子目录
            file(GLOB ORT_SUBDIRS "${onnxruntime_SOURCE_DIR}/onnxruntime-*")
            if(ORT_SUBDIRS)
                list(GET ORT_SUBDIRS 0 ORT_SUBDIR)
                set(ONNXRUNTIME_INCLUDE_DIR "${ORT_SUBDIR}/include" CACHE PATH "" FORCE)
                set(ONNXRUNTIME_LIB_DIR "${ORT_SUBDIR}/lib" CACHE PATH "" FORCE)
            endif()
        endif()

        find_library(ONNXRUNTIME_LIB
            NAMES onnxruntime
            PATHS ${ONNXRUNTIME_LIB_DIR}
            NO_DEFAULT_PATH
        )

        if(ONNXRUNTIME_LIB)
            set(BUILD_ONNX_ENABLE ON)
            message(STATUS "ONNX Runtime downloaded: ${ONNXRUNTIME_LIB}")
        else()
            message(WARNING "ONNX Runtime download failed, falling back to stub")
            set(BUILD_ONNX_ENABLE OFF)
        endif()
    endif()
else()
    message(STATUS "BUILD_ONNX=OFF - ONNX Runtime support disabled")
endif()

# OpenCV
find_package(OpenCV REQUIRED)

# Qt6 (可选，用于示例界面)
find_package(Qt6 COMPONENTS Widgets Core Gui Test)

include_directories(${OpenCV_INCLUDE_DIRS} include)

# === ONNX Runtime 头文件路径 ===
if(BUILD_ONNX_ENABLE)
    if(ONNXRUNTIME_INCLUDE_DIR)
        include_directories(${ONNXRUNTIME_INCLUDE_DIR})
    endif()
    add_compile_definitions(BUILD_ONNX_ENABLE)
endif()

# 核心库
file(GLOB SOURCES "src/*.cpp")
# ONNXDetector_stub.cpp 和 ONNXDetector.cpp 互斥
if(BUILD_ONNX_ENABLE)
    list(FILTER SOURCES EXCLUDE REGEX "ONNXDetector_stub\\.cpp$")
else()
    list(FILTER SOURCES EXCLUDE REGEX "ONNXDetector\\.cpp$")
endif()

add_library(VisionPostProcess SHARED ${SOURCES})
target_link_libraries(VisionPostProcess ${OpenCV_LIBS})
target_include_directories(VisionPostProcess PUBLIC include)

# === 链接ONNX Runtime ===
if(BUILD_ONNX_ENABLE)
    if(TARGET onnxruntime)
        target_link_libraries(VisionPostProcess onnxruntime)
    elseif(ONNXRUNTIME_LIB)
        target_link_libraries(VisionPostProcess ${ONNXRUNTIME_LIB})
    endif()
endif()

# 示例（需要Qt）
if(Qt6_FOUND)
    add_subdirectory(examples)
endif()

# 测试
enable_testing()
add_subdirectory(tests)
