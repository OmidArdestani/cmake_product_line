get_target_property(core_proto_dir PLCore::Protocol PL_PROTO_SOURCE_DIR)
set(proto_file "${CMAKE_CURRENT_SOURCE_DIR}/product.proto")
set(gen_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${gen_dir}")
set(generated
    "${gen_dir}/product.pb.cc" "${gen_dir}/product.pb.h"
    "${gen_dir}/product.grpc.pb.cc" "${gen_dir}/product.grpc.pb.h"
)
add_custom_command(
    OUTPUT ${generated}
    COMMAND protobuf::protoc
    ARGS "--proto_path=${CMAKE_CURRENT_SOURCE_DIR}" "--proto_path=${core_proto_dir}"
         "--cpp_out=${gen_dir}" "--grpc_out=${gen_dir}"
         "--plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>" "${proto_file}"
    DEPENDS "${proto_file}" "${core_proto_dir}/module.proto"
            protobuf::protoc gRPC::grpc_cpp_plugin
    VERBATIM
)
add_library(Product_1_api STATIC ${generated})
target_include_directories(Product_1_api PUBLIC "$<BUILD_INTERFACE:${gen_dir}>")
target_link_libraries(Product_1_api PUBLIC PLCore::Protocol gRPC::grpc++)
