include(GoogleTest)
add_executable(Product_2Tests ProductTests.cpp)
target_link_libraries(Product_2Tests PRIVATE Product_2 PLCore::GuiTestMain)
gtest_discover_tests(Product_2Tests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_2." PROPERTIES TIMEOUT 20)

add_executable(Product_2ApiTests ApiTests.cpp)
target_link_libraries(Product_2ApiTests PRIVATE Product_2 Product_2_api PLCore::TestMain)
gtest_discover_tests(Product_2ApiTests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_2." PROPERTIES TIMEOUT 20)
