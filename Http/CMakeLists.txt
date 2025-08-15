cmake_minimum_required(VERSION 3.14)

project(Http LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

file(GLOB_RECURSE Http_src "./*.cpp" "./*.h")

add_library(Http STATIC
    ${Http_src}
)

target_link_libraries(Http
    PRIVATE Qt${QT_VERSION_MAJOR}::Core
    PRIVATE Qt${QT_VERSION_MAJOR}::HttpServer
    Executor
)


