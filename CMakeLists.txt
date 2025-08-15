cmake_minimum_required(VERSION 3.16)

project(HeatShakerDevice LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core HttpServer)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core HttpServer)

add_executable(HeatShakerDevice
    main.cpp
)

#添加 third_party 头文件
target_include_directories(HeatShakerDevice PRIVATE
    ${CMAKE_SOURCE_DIR}/third_party/include/unix
    ${CMAKE_SOURCE_DIR}/third_party/include
    ${CMAKE_SOURCE_DIR}/third_party/include/timers_unix
)

#添加 eds 头文件
target_include_directories(HeatShakerDevice PRIVATE
    ${CMAKE_SOURCE_DIR}/eds
)

add_subdirectory(log)
add_subdirectory(DataHandler)
add_subdirectory(third_party)
add_subdirectory(eds)
add_subdirectory(Executor)
add_subdirectory(Http)


target_link_libraries(HeatShakerDevice
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::HttpServer
    Log
    dataHandler
    third_party
    eds
    Executor
    Http
)

include(GNUInstallDirs)
install(TARGETS HeatShakerDevice
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
