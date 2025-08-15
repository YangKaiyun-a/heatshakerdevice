cmake_minimum_required(VERSION 3.14)

project(dataHandler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

file(GLOB_RECURSE dataHandler_src "./*.cpp" "./*.h")

add_library(dataHandler STATIC
    ${dataHandler_src}
)

target_link_libraries(dataHandler
    PRIVATE Qt${QT_VERSION_MAJOR}::Core
)
