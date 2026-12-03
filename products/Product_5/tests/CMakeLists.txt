include(GoogleTest)
add_executable(Product_5Tests ProductTests.cpp)
target_link_libraries(Product_5Tests PRIVATE Product_5 PLCore::GuiTestMain)
gtest_discover_tests(Product_5Tests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_5." PROPERTIES TIMEOUT 20)

add_executable(Product_5ApiTests ApiTests.cpp)
target_link_libraries(Product_5ApiTests PRIVATE Product_5 Product_5_api PLCore::TestMain)
gtest_discover_tests(Product_5ApiTests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_5." PROPERTIES TIMEOUT 20)
