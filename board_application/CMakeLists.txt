cmake_minimum_required(VERSION 3.21)
project(BoardApplication VERSION 1.0 LANGUAGES CXX)

# Qt's resource command uses VERBATIM; CMake 4.2 AUTORCC's Makefile rule
# incorrectly escapes apostrophes in an in-tree build path on this checkout.
if(QT_VERSION_MAJOR EQUAL 6)
    qt6_add_resources(board_resources src/resources/icons.qrc)
else()
    qt5_add_resources(board_resources src/resources/icons.qrc)
endif()
add_library(board_host STATIC
    src/mainwindow.cpp src/mainwindow.h src/mainwindow.ui
    src/Menus/ApplicationMenus.cpp src/Menus/ApplicationIcons.cpp
    src/Tools/ToolController.cpp
    src/ProductLineAPI/grpcapiserver.h src/ProductLineAPI/grpcapiserver.cpp
    ${board_resources}
)
set_target_properties(board_host PROPERTIES AUTOMOC ON AUTOUIC ON)
target_include_directories(board_host PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(board_host PUBLIC PLCore::Core
    PRIVATE ProductLine::SelectedProduct gRPC::grpc++ Threads::Threads)

add_executable(board_application src/main.cpp)
target_link_libraries(board_application PRIVATE board_host)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
