# Product 1 tests

`ProductTests.cpp` tests product logic, customized module names, and view/command
behavior using a QApplication. `ApiTests.cpp` exercises the product-owned service
through real gRPC clients, with deadlines and ephemeral ports. CMake builds
`Product_1Tests` and `Product_1ApiTests` only when Product_1 is selected and
`BUILD_TESTING=ON`. Build first, then run `ctest --preset product-1` or select
individual `Product_1.` tests in VS Code's CMake/CTest integration.
