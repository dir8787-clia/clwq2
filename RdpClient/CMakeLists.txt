cmake_minimum_required(VERSION 3.16)
project(LinuxRdpClient VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Network)

# Find FreeRDP via pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(FREERDP REQUIRED freerdp2 winpr2)

set(SOURCES
    src/main.cpp
    src/core/RdpClient.cpp
    src/data/DatabaseManager.cpp
    src/ui/MainWindow.cpp
)

set(HEADERS
    src/core/RdpClient.h
    src/core/RdpContext.h
    src/core/RdpThread.h
    src/data/ConnectionProfile.h
    src/data/DatabaseManager.h
    src/ui/MainWindow.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    ${FREERDP_LIBRARIES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${FREERDP_INCLUDE_DIRS}
)

target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
