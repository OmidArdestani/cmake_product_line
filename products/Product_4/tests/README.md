# Product 4 tests

`ProductTests.cpp` tests product logic, customized module names, and view/command
behavior using a QApplication. `ApiTests.cpp` exercises the product-owned service
through real gRPC clients, with deadlines and ephemeral ports. CMake builds
`Product_4Tests` and `Product_4ApiTests` only when Product_4 is selected and
`BUILD_TESTING=ON`. Build first, then run `ctest --preset product-4` or select
individual `Product_4.` tests in VS Code's CMake/CTest integration.
