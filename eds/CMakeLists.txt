cmake_minimum_required(VERSION 3.14)

project(eds LANGUAGES C)

file(GLOB_RECURSE eds_src "./*.c" "./*.h")

add_library(eds STATIC
    ${eds_src}
)

# 添加头文件，方便包含头文件
target_include_directories(eds PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/include/unix
    ${CMAKE_SOURCE_DIR}/third_party/include/
    ${CMAKE_SOURCE_DIR}/third_party/include/timers_unix
)

target_link_libraries(eds
    third_party
)
