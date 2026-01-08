# CMakeLists.txt (project root)
cmake_minimum_required(VERSION 3.16)
project(ringbuffer_test LANGUAGES C)

# 启用测试
include(CTest)

# 设置 C 标准
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_subdirectory(third/Unity unity_build)
add_subdirectory(source ringbuffer_lib)

# 测试可执行文件
add_executable(ringbuffer_tests
    test/test_ring_buffer.c
)

# 链接依赖
target_link_libraries(ringbuffer_tests
    ringbuffer
    unity
)

# 包含头文件路径
target_include_directories(ringbuffer_tests PRIVATE
    source/inc
    third/Unity/src
)

# 启用测试（让 ctest 能发现）
if(BUILD_TESTING)
    add_test(NAME ringbuffer_tests COMMAND ringbuffer_tests)
endif()
