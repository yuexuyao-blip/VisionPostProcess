# tests/CMakeLists.txt

find_package(OpenCV REQUIRED)

# 单元测试
add_executable(test_detection test_detection.cpp)
target_link_libraries(test_detection VisionPostProcess)

add_executable(test_annotator test_annotator.cpp)
target_link_libraries(test_annotator VisionPostProcess)

add_executable(test_counter test_counter.cpp)
target_link_libraries(test_counter VisionPostProcess)

add_executable(test_tracker test_tracker.cpp)
target_link_libraries(test_tracker VisionPostProcess)

# 新增测试
add_executable(test_video test_video.cpp)
target_link_libraries(test_video VisionPostProcess)

add_executable(test_geometry test_geometry.cpp)
target_link_libraries(test_geometry VisionPostProcess)

add_executable(test_draw test_draw.cpp)
target_link_libraries(test_draw VisionPostProcess)

# 新增工具类测试
add_executable(test_fps_monitor test_fps_monitor.cpp)
target_link_libraries(test_fps_monitor VisionPostProcess)

add_executable(test_smoother test_smoother.cpp)
target_link_libraries(test_smoother VisionPostProcess)

add_executable(test_slicer test_slicer.cpp)
target_link_libraries(test_slicer VisionPostProcess)

add_executable(test_compact_mask test_compact_mask.cpp)
target_link_libraries(test_compact_mask VisionPostProcess)

# 性能基准测试
add_executable(benchmark benchmark.cpp)
target_link_libraries(benchmark VisionPostProcess)

# CTest注册
add_test(NAME test_detection COMMAND test_detection)
add_test(NAME test_annotator COMMAND test_annotator)
add_test(NAME test_counter COMMAND test_counter)
add_test(NAME test_tracker COMMAND test_tracker)
add_test(NAME test_video COMMAND test_video)
add_test(NAME test_geometry COMMAND test_geometry)
add_test(NAME test_draw COMMAND test_draw)
add_test(NAME test_fps_monitor COMMAND test_fps_monitor)
add_test(NAME test_smoother COMMAND test_smoother)
add_test(NAME test_slicer COMMAND test_slicer)
add_test(NAME test_compact_mask COMMAND test_compact_mask)

# ONNX检测器测试
add_executable(test_onnx test_onnx.cpp)
target_link_libraries(test_onnx VisionPostProcess)
add_test(NAME test_onnx COMMAND test_onnx)
