cmake_minimum_required(VERSION 3.21)
project(PLCore VERSION 1.0 LANGUAGES CXX)

find_package(Threads REQUIRED)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Svg)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Svg)

add_library(pl_core STATIC
    include/pl_core/module.h
    src/MenuSystem/MenuRegistry.cpp
    src/MenuSystem/IconProvider.cpp
)
add_library(PLCore::Core ALIAS pl_core)
set_target_properties(pl_core PROPERTIES AUTOMOC ON)
target_include_directories(pl_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(pl_core PUBLIC
    Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Gui Qt${QT_VERSION_MAJOR}::Widgets
    Threads::Threads
    PRIVATE Qt${QT_VERSION_MAJOR}::Svg
)
target_compile_features(pl_core PUBLIC cxx_std_17)

# Shared wire messages are a separate target. Internal Core contracts have no
# protobuf/gRPC dependency, and the application never includes generated headers.
add_subdirectory(api)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
