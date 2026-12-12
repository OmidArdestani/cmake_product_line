# Developer workflow

## Build, tests, and VS Code

The root `BUILD_TESTING` option defaults to ON. Core owns its unit, icon, and
menu tests. Each selected product owns its logic/UI tests and separate gRPC
client tests. Host tests reuse `board_host`, check shell contributions, RPC to
UI propagation, bind failure/retry, restart, closing during startup, and shutdown
of an in-flight request while Qt timers continue to run. Test `.cpp` files are
never compiled into the production application.

```sh
cmake --preset product-3 -DCMAKE_PREFIX_PATH="/path/to/Qt"
cmake --build --preset product-3
ctest --preset product-3
ctest --test-dir build/product-3 --show-only=json-v1
ctest --test-dir build/product-3 -R '^Product_3\.ProductApi\.' --output-on-failure
```

`gtest_discover_tests()` enumerates each built executable using
`--gtest_list_tests`, with distinct `Core.`, `Product_N.`, and `Product_N.Host.`
prefixes. `PRE_TEST` delays discovery until CTest runs or lists tests. Before
building, CTest may list `*_NOT_BUILT` placeholders. Test names and deadlines
appear in CTest's JSON output. GUI test entry points set
`QT_QPA_PLATFORM=offscreen` unless you already chose a platform. Tests requiring
RPCs use ephemeral loopback ports, so suites can run in parallel.
See the [CMake GoogleTest module](https://cmake.org/cmake/help/latest/module/GoogleTest.html).

In VS Code install CMake Tools and the C++ tooling you use. Run **CMake: Select
Configure Preset**, choose a product, then **CMake: Configure** and **CMake:
Build**. Refresh the Testing view to discover individual CTest tests, and run
or debug them there. Use a Debug preset for debugging. CMake Tools must point
at the selected preset's build tree. The repository emits
`compile_commands.json` for generated includes and editor integration.

Keep existing workspace settings; merge these portable preferences if useful:

```json
{
  "cmake.useCMakePresets": "always",
  "cmake.ctest.testSuiteDelimiter": "\\.",
  "cmake.ctest.testSuiteDelimiterMaxOccurrence": 1
}
```

Use the `release` preset or `-DCMAKE_BUILD_TYPE=Release` for a release build.
Use different binary directories for different products/providers/build modes.
To run all existing product suites, configure and test `product-1` through
`product-5` separately. There is deliberately no build linking all product
factories together. `-DBUILD_TESTING=OFF` removes GoogleTest and all tests.

CMake 4.2's Unix Makefiles AUTORCC rule mishandles an apostrophe in a build path.
The host uses Qt's explicit resource helper (a quoted `VERBATIM` custom command),
so the current checkout and in-tree build directories work without relocation.

## Add a product

1. Add `products/<Name>` with `api`, `include/<Name>`, `src`, `docs`, and `tests`.
   Use an existing product's structure and retain only modules the new product
   actually needs. Give the wire API a distinct package name.
2. Implement `pl::IProduct`, or derive from `pl::Product`. Compose its modules
   during construction; expose stable module pointers; contribute one owned view
   and its commands; register product-owned services through `IServiceRegistrar`.
3. Define `std::unique_ptr<pl::IProduct> pl::createProduct()` in that product's
   static library. Do not add registration globals or change the common main.
4. Define a `<Name>_api` target in `api/CMakeLists.txt` for the schema/codegen.
   Follow the existing dependency on `PLCore::Protocol` and `gRPC::grpc++`.
   Link it privately from `<Name>`, keeping generated headers off the host's
   public include path. Keep all generated code under the binary directory.
5. Add `<Name>` to `PL_PRODUCTS` in `cmake/ProductConfig.cmake` and add matching
   configure/build/test presets. The selector already adds just that subdirectory
   and creates `ProductLine::SelectedProduct`.
6. Add product-local GoogleTest targets and `gtest_discover_tests()` with a unique
   prefix. Test real client calls, negative inputs/status codes, module behavior,
   and queued UI updates. Core supplies `PLCore::TestMain` (QCoreApplication) and
   `PLCore::GuiTestMain` (offscreen QApplication) when testing is enabled.
7. The current host integration tests share the existing products' compatible
   RPC shapes. For a new, different schema, adapt their client test fixture and
   `PL_TEST_PRODUCT_NAMESPACE` selection under `board_application/tests`.
   This is test code only; the production host has no schema dependency.

## Customize a Core module

Keep the customization in the product. Existing `ProductModule<CoreModuleType>`
classes override naming while using Core's synchronized enable/run behavior.
For a different capability, derive from the appropriate base only when its
contract fits; otherwise compose a product-specific object and expose the
needed operation through the product service/view.

```cpp
// products/<Name>/include/<Name>/modules.h
class AcquisitionModule final : public pl::CoreModule1 {
public:
    QString name() const override { return QStringLiteral("Acquisition"); }
};

// In the product constructor:
addModule<AcquisitionModule>();
```

Only override operations with a clear behavior contract. Preserve concurrency,
disabled-state semantics, signal delivery, and cancellation where applicable.
Do not put product-specific behavior into Core to force all products to share
it. If adding actual long work, keep it off the Qt event loop, protect new shared
state, and make RPC cancellation observable. Put tests beside that product.

## Change schemas or UI contributions

Product wire APIs are in `products/<Name>/api/product.proto`; shared wire types
are in `libs/pl_core/api/module.proto`. Preserve existing field numbers and use
backwards-compatible schema changes for deployed clients. Update the product's
`docs/README.md` and its real-client tests together.

For UI changes, use only `IApplication` during attachment. The host chooses
command placement. Product commands implement behavior and may retain a
`QPointer` to their own view. Queued worker connections must use a receiver
context whose lifetime bounds the callback. See
[host extension examples](../board_application/docs/menu-system.md).
