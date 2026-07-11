cmake_minimum_required(VERSION 3.20)
project(VisionPostProcess VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# OpenCV
find_package(OpenCV REQUIRED)

# Qt6 (可选，用于示例界面)
find_package(Qt6 COMPONENTS Widgets Core Gui OPTIONAL_COMPONENTS)

include_directories(${OpenCV_INCLUDE_DIRS} include)

# 核心库
file(GLOB SOURCES "src/*.cpp")
add_library(VisionPostProcess SHARED ${SOURCES})
target_link_libraries(VisionPostProcess ${OpenCV_LIBS})
target_include_directories(VisionPostProcess PUBLIC include)

# 示例（需要Qt）
if(Qt6_FOUND)
    add_subdirectory(examples)
endif()

# 测试
enable_testing()
add_subdirectory(tests)
