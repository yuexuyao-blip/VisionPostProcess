# CMake Integration Example

This directory shows how to integrate VisionPostProcess into your CMake project.

## Quick Start

```bash
mkdir build && cd build
cmake ..
make -j8
./vpp_example
```

The example loads an image (or creates a placeholder), annotates one detection box, and saves `output.jpg`.

## Integration Methods

### Method 1: FetchContent (Recommended)

```cmake
include(FetchContent)
FetchContent_Declare(
    vpp
    GIT_REPOSITORY https://github.com/yuexuyao-blip/VisionPostProcess.git
    GIT_TAG        main
)
FetchContent_MakeAvailable(vpp)

target_link_libraries(your_app PRIVATE VisionPostProcess)
```

This automatically downloads and builds VisionPostProcess. Your project just needs OpenCV installed.

### Method 2: add_subdirectory (Local Clone)

If you've cloned VisionPostProcess locally:

```cmake
add_subdirectory(/path/to/VisionPostProcess vpp)
target_link_libraries(your_app PRIVATE VisionPostProcess)
```

### Method 3: Install Then find_package

```bash
# Install VisionPostProcess first
cd VisionPostProcess
mkdir build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=/usr/local
make -j8 && sudo make install
```

Then in your project:

```cmake
find_package(VisionPostProcess REQUIRED)
target_link_libraries(your_app PRIVATE VisionPostProcess::vpp)
```

## Prerequisites

- OpenCV 4.x (`brew install opencv` on macOS, `apt install libopencv-dev` on Ubuntu)
- CMake 3.16+
- C++17 compiler

## What Links Automatically

VisionPostProcess's CMakeLists.txt handles:
- OpenCV dependency (via `find_package`)
- Include paths (`include/` directory exported as PUBLIC)
- Shared library (`libVisionPostProcess.so` / `.dylib`)

You just link `vpp` and everything follows.
