include(GoogleTest)
add_executable(Product_3Tests ProductTests.cpp)
target_link_libraries(Product_3Tests PRIVATE Product_3 PLCore::GuiTestMain)
gtest_discover_tests(Product_3Tests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_3." PROPERTIES TIMEOUT 20)

add_executable(Product_3ApiTests ApiTests.cpp)
target_link_libraries(Product_3ApiTests PRIVATE Product_3 Product_3_api PLCore::TestMain)
gtest_discover_tests(Product_3ApiTests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_3." PROPERTIES TIMEOUT 20)
