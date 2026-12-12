include(GoogleTest)
add_executable(Product_1Tests ProductTests.cpp)
target_link_libraries(Product_1Tests PRIVATE Product_1 PLCore::GuiTestMain)
gtest_discover_tests(Product_1Tests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_1." PROPERTIES TIMEOUT 20)

add_executable(Product_1ApiTests ApiTests.cpp)
target_link_libraries(Product_1ApiTests PRIVATE Product_1 Product_1_api PLCore::TestMain)
gtest_discover_tests(Product_1ApiTests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_1." PROPERTIES TIMEOUT 20)
