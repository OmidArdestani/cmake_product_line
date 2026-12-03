# Product 5 tests

`ProductTests.cpp` tests product logic, customized module names, and view/command
behavior using a QApplication. `ApiTests.cpp` exercises the product-owned service
through real gRPC clients, with deadlines and ephemeral ports. CMake builds
`Product_5Tests` and `Product_5ApiTests` only when Product_5 is selected and
`BUILD_TESTING=ON`. Build first, then run `ctest --preset product-5` or select
individual `Product_5.` tests in VS Code's CMake/CTest integration.
