include(GoogleTest)
add_executable(Product_4Tests ProductTests.cpp)
target_link_libraries(Product_4Tests PRIVATE Product_4 PLCore::GuiTestMain)
gtest_discover_tests(Product_4Tests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_4." PROPERTIES TIMEOUT 20)

add_executable(Product_4ApiTests ApiTests.cpp)
target_link_libraries(Product_4ApiTests PRIVATE Product_4 Product_4_api PLCore::TestMain)
gtest_discover_tests(Product_4ApiTests DISCOVERY_MODE PRE_TEST
    TEST_PREFIX "Product_4." PROPERTIES TIMEOUT 20)
