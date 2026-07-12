cmake_minimum_required(VERSION 3.16)
project(vpp_example LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Method 1: FetchContent (recommended) ──────────────────────
include(FetchContent)
FetchContent_Declare(
    vpp
    GIT_REPOSITORY https://github.com/yuexuyao-blip/VisionPostProcess.git
    GIT_TAG        main
)
FetchContent_MakeAvailable(vpp)

# ── Method 2: add_subdirectory (if you have it locally) ───────
# add_subdirectory(/path/to/VisionPostProcess vpp)
# target_link_libraries(vpp_example PRIVATE VisionPostProcess)

add_executable(vpp_example main.cpp)
target_link_libraries(vpp_example PRIVATE VisionPostProcess)

# Linux: need to link OpenCV explicitly
find_package(OpenCV REQUIRED)
target_link_libraries(vpp_example PRIVATE ${OpenCV_LIBS})
