cmake_minimum_required(VERSION 3.10)
project(VideoProcessor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找线程库
find_package(Threads REQUIRED)

# 设置源文件
set(SOURCES
    main.cpp
    cpp_video_processor.cpp
)

# 设置头文件
set(HEADERS
    cpp_video_processor.h
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接线程库
target_link_libraries(${PROJECT_NAME} PRIVATE Threads::Threads)

# Windows特定设置
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE ws2_32 winmm)
    add_definitions(-D_WIN32_WINNT=0x0601)
endif()

# 设置输出目录
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 安装规则
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# 创建发布包
set(CPACK_PACKAGE_NAME "VideoProcessor")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "AI Video Processing System")
set(CPACK_PACKAGE_VENDOR "AI Video Processing Team")

if(WIN32)
    set(CPACK_GENERATOR "ZIP")
else()
    set(CPACK_GENERATOR "TGZ")
endif()

include(CPack)