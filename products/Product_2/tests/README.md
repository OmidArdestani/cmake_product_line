# Product 2 tests

`ProductTests.cpp` tests product logic, customized module names, and view/command
behavior using a QApplication. `ApiTests.cpp` exercises the product-owned service
through real gRPC clients, with deadlines and ephemeral ports. CMake builds
`Product_2Tests` and `Product_2ApiTests` only when Product_2 is selected and
`BUILD_TESTING=ON`. Build first, then run `ctest --preset product-2` or select
individual `Product_2.` tests in VS Code's CMake/CTest integration.
