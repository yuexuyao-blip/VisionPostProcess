# examples/CMakeLists.txt

# VisionInspector - 工业视觉检测界面
add_executable(VisionInspector
    VisionInspector.cpp
    VisionInspector.h
)

target_link_libraries(VisionInspector
    VisionPostProcess
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Test
    ${OpenCV_LIBS}
)

# 确保中文字符串以UTF-8编码编译
target_compile_options(VisionInspector PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-finput-charset=UTF-8>
)

set_target_properties(VisionInspector PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

if(APPLE)
    set_target_properties(VisionInspector PROPERTIES MACOSX_BUNDLE TRUE)
endif()

# 复制i18n文件到构建目录（运行时JSON语言文件）
add_custom_command(TARGET VisionInspector POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/i18n
    $<TARGET_FILE_DIR:VisionInspector>/i18n
)
