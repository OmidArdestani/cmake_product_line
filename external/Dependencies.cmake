# --------------------------------------------------------------------------
# Helper: suppress all compiler warnings for every target defined under an
# external subdirectory.  Call this after add_subdirectory(external/...).
# Only non-INTERFACE targets receive compile options; INTERFACE targets have
# no translation unit of their own so -w would be silently ignored anyway.
# --------------------------------------------------------------------------
function(disable_warnings_for_directory dir)
    get_property(_subdirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(_sub IN LISTS _subdirs)
        disable_warnings_for_directory("${_sub}")
    endforeach()
    get_property(_targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    foreach(_tgt IN LISTS _targets)
        get_target_property(_type "${_tgt}" TYPE)
        if(_type STREQUAL "STATIC_LIBRARY"
                OR _type STREQUAL "SHARED_LIBRARY"
                OR _type STREQUAL "MODULE_LIBRARY"
                OR _type STREQUAL "OBJECT_LIBRARY"
                OR _type STREQUAL "EXECUTABLE")
            if(MSVC)
                target_compile_options("${_tgt}" PRIVATE /w)
            else()
                target_compile_options("${_tgt}" PRIVATE -w)
            endif()
        endif()
    endforeach()
endfunction()

set(PL_GRPC_PROVIDER "vendored" CACHE STRING "gRPC/Protobuf provider: vendored or system")
set_property(CACHE PL_GRPC_PROVIDER PROPERTY STRINGS vendored system)
if(PL_GRPC_PROVIDER STREQUAL "system")
    find_package(Protobuf CONFIG REQUIRED)
    find_package(gRPC CONFIG REQUIRED)
elseif(PL_GRPC_PROVIDER STREQUAL "vendored")
    if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/grpc/third_party/protobuf/CMakeLists.txt")
        message(FATAL_ERROR "Initialize dependencies: git submodule update --init --recursive")
    endif()
    # --------------------------------------------------------------------------
    # gRPC (vendored submodule) — provides grpc++, libprotobuf, protoc and
    # grpc_cpp_plugin used by shared-core and product-specific APIs.
    # EXCLUDE_FROM_ALL keeps unused gRPC targets out of the default build.
    # --------------------------------------------------------------------------
    set(gRPC_INSTALL OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(RE2_BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(ABSL_BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(ZLIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_CSHARP_EXT OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_GRPC_CSHARP_PLUGIN OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_GRPC_NODE_PLUGIN OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_GRPC_OBJECTIVE_C_PLUGIN OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_GRPC_PHP_PLUGIN OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_GRPC_PYTHON_PLUGIN OFF CACHE BOOL "" FORCE)
    set(gRPC_BUILD_GRPC_RUBY_PLUGIN OFF CACHE BOOL "" FORCE)
    set(protobuf_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(protobuf_INSTALL OFF CACHE BOOL "" FORCE)
    set(ABSL_PROPAGATE_CXX_STD ON CACHE BOOL "" FORCE)
    set(ABSL_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    # Keep the third-party gRPC runtime shared while core and product code are static.
    set(BUILD_SHARED_LIBS_SAVED ${BUILD_SHARED_LIBS})
    set(BUILD_SHARED_LIBS ON)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/grpc" "${CMAKE_BINARY_DIR}/external/grpc" EXCLUDE_FROM_ALL)
    disable_warnings_for_directory(${CMAKE_CURRENT_LIST_DIR}/grpc)
    set(BUILD_SHARED_LIBS ${BUILD_SHARED_LIBS_SAVED})

    if(NOT TARGET gRPC::grpc++)
        add_library(gRPC::grpc++ ALIAS grpc++)
    endif()
    if(NOT TARGET gRPC::grpc_cpp_plugin)
        add_executable(gRPC::grpc_cpp_plugin ALIAS grpc_cpp_plugin)
    endif()
else()
    message(FATAL_ERROR "Unknown PL_GRPC_PROVIDER '${PL_GRPC_PROVIDER}'; use vendored or system")
endif()

# --------------------------------------------------------------------------
# GoogleTest (only when testing is enabled)
# --------------------------------------------------------------------------
if(BUILD_TESTING)
    if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/gtest/CMakeLists.txt")
        message(FATAL_ERROR "Initialize GoogleTest: git submodule update --init external/gtest")
    endif()
    # Recommended gtest settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/gtest" "${CMAKE_BINARY_DIR}/external/gtest" EXCLUDE_FROM_ALL)
    disable_warnings_for_directory(${CMAKE_CURRENT_LIST_DIR}/gtest)
endif()

