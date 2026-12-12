# Product 3 tests

`ProductTests.cpp` tests product logic, customized module names, and view/command
behavior using a QApplication. `ApiTests.cpp` exercises the product-owned service
through real gRPC clients, with deadlines and ephemeral ports. CMake builds
`Product_3Tests` and `Product_3ApiTests` only when Product_3 is selected and
`BUILD_TESTING=ON`. Build first, then run `ctest --preset product-3` or select
individual `Product_3.` tests in VS Code's CMake/CTest integration.
