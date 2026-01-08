# source/CMakeLists.txt
add_library(ringbuffer
    src/ring_buffer.c
)

# 设置公共头文件目录
target_include_directories(ringbuffer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/inc>
    $<INSTALL_INTERFACE:include>
)

# 设置 C 标准
set_target_properties(ringbuffer PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
)

# 可选：导出目标（便于 install 后 find_package 使用）
install(TARGETS ringbuffer
    EXPORT ringbufferTargets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY inc/
    DESTINATION include
)

install(EXPORT ringbufferTargets
    FILE ringbufferTargets.cmake
    NAMESPACE ringbuffer::
    DESTINATION lib/cmake/ringbuffer
)

# 生成配置文件（供 find_package 使用）
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/ringbufferConfigVersion.cmake"
    VERSION 1.0
    COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ringbufferConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ringbufferConfig.cmake
    INSTALL_DESTINATION lib/cmake/ringbuffer
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/ringbufferConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/ringbufferConfigVersion.cmake
    DESTINATION lib/cmake/ringbuffer
)
