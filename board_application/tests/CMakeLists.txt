include(GoogleTest)
add_executable(BoardApplicationTests test_product_menus.cpp test_server_lifecycle.cpp)
target_link_libraries(BoardApplicationTests PRIVATE board_host ProductLine::SelectedProduct
    ${PRODUCT_NAME}_api PLCore::GuiTestMain gRPC::grpc++)
gtest_discover_tests(BoardApplicationTests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "${PRODUCT_NAME}.Host." PROPERTIES TIMEOUT 25)
add_test(NAME "${PRODUCT_NAME}.ApplicationSmoke"
    COMMAND board_application --smoke-test --api-address 127.0.0.1:0)
set_tests_properties("${PRODUCT_NAME}.ApplicationSmoke" PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 25)
string(REGEX REPLACE "Product_" "" product_number "${PRODUCT_NAME}")
target_compile_definitions(BoardApplicationTests PRIVATE
    "PL_TEST_PRODUCT_NAMESPACE=plapi::product${product_number}")
