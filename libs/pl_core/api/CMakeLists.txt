if(NOT TARGET protobuf::protoc)
    find_package(Protobuf CONFIG REQUIRED)
endif()
set(proto_file "${CMAKE_CURRENT_SOURCE_DIR}/module.proto")
set(gen_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${gen_dir}")
add_custom_command(
    OUTPUT "${gen_dir}/module.pb.cc" "${gen_dir}/module.pb.h"
    COMMAND protobuf::protoc
    ARGS "--proto_path=${CMAKE_CURRENT_SOURCE_DIR}" "--cpp_out=${gen_dir}" "${proto_file}"
    DEPENDS "${proto_file}" protobuf::protoc
    VERBATIM
)
add_library(pl_core_protocol STATIC "${gen_dir}/module.pb.cc" "${gen_dir}/module.pb.h")
add_library(PLCore::Protocol ALIAS pl_core_protocol)
target_include_directories(pl_core_protocol PUBLIC "$<BUILD_INTERFACE:${gen_dir}>")
target_link_libraries(pl_core_protocol PUBLIC protobuf::libprotobuf)
target_compile_features(pl_core_protocol PUBLIC cxx_std_17)
set_property(TARGET pl_core_protocol PROPERTY PL_PROTO_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
