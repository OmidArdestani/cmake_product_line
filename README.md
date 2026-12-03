# CMake Product Line

One Qt Widgets desktop host, one shared Core, and exactly one selected product
per build. The existing five products and module combinations are retained.
The current directory names (`board_application`, `libs/pl_core`) are preserved.

| Product | Customized Core modules | Configure preset |
|---|---|---|
| Product_1 | 1, 2 | `product-1` |
| Product_2 | 2, 3 | `product-2` |
| Product_3 | 2, 3, 4 | `product-3` |
| Product_4 | 2, 4 | `product-4` |
| Product_5 | 1, 3, 4 | `product-5` |

```text
board_application/       Common main(), shell, server lifecycle, host tests
libs/pl_core/            Internal C++ contracts, modules, menus, shared messages
products/Product_N/     Product logic, view, API, documentation, tests
  api/                  .proto and generated-code CMake target
  include/Product_N/    Product module customizations
  src/                  Factory, product composition and service implementation
  docs/                 Product usage and wire API
  tests/                Unit/UI tests and gRPC client tests
documents/              Architecture, developer workflow, future composition
external/               Pinned gRPC/Protobuf and GoogleTest submodules
```

## Build and run

Requirements: CMake 3.21+, a C++17 compiler, Qt 6 or Qt 5.15 with Widgets and
SVG, and the initialized dependency submodules. Qt 6.11 on macOS is the local
validation environment. Cross-compilation is not configured by these presets.

```sh
git submodule update --init --recursive
cmake --preset product-1 -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x/platform"
cmake --build --preset product-1
ctest --preset product-1
./build/product-1/bin/board_application
```

Use `product-2` through `product-5` in **all three commands** to select another
product and its separate build directory. Alternatively:

```sh
cmake -S . -B build/my-product -DPRODUCT_NAME=Product_3 \
  -DCMAKE_PREFIX_PATH="/path/to/Qt/6.x/platform" -DBUILD_TESTING=ON
cmake --build build/my-product --parallel 6
ctest --test-dir build/my-product --output-on-failure
```

`PRODUCT_NAME` accepts only the five names in the table. Invalid names fail
before dependency lookup. Only that product's library, API, and tests are added
to the build. `CURRENT_PRODUCT` is accepted once for migrating an existing
cache; conflicting old/new selections are rejected. Use `PRODUCT_NAME` thereafter.

The `release` preset builds Product_1 in Release mode (override `PRODUCT_NAME`
if needed). The existing `macos-qt` preset retains the Qt installation under
`/Volumes/Mac-Ex-SSD/Qt/6.11.0/macos` and the build directory `$HOME/pl_build`.
Use `CMakeUserPresets.json` for other machine-specific paths.

The default `PL_GRPC_PROVIDER=vendored` builds gRPC and its Protocol Buffers
from the revisions recorded by Git. For an already installed, compatible
Protobuf/gRPC pair, configure a **separate** build with
`-DPL_GRPC_PROVIDER=system`; add their installation prefix to
`CMAKE_PREFIX_PATH` as necessary. GoogleTest still uses `external/gtest`.
Do not mix protoc from one provider with libraries from another.

For a production-only build use `-DBUILD_TESTING=OFF`; no GoogleTest targets
or test executables are configured. Build `board_application` to build only
the application and its required libraries.

## API and tests

The API starts automatically inside the application, listening on
`127.0.0.1:50051`. Configure it with `--api-address host:port`; use
`127.0.0.1:0` to request an available port, shown in the status bar and log.
Tools → Stop API / Run API controls the same server. Bind failures appear in
the status bar and log and leave the UI available for retry.

```sh
./build/product-1/bin/board_application --api-address 127.0.0.1:50052
ctest --test-dir build/product-1 -N
ctest --test-dir build/product-1 -R '^Product_1\.' --output-on-failure
QT_QPA_PLATFORM=offscreen ./build/product-1/bin/board_application \
  --smoke-test --api-address 127.0.0.1:0
```

Tests use GoogleTest with `gtest_discover_tests(DISCOVERY_MODE PRE_TEST)`.
Build first, then CTest or VS Code CMake Tools can enumerate individual tests.
GUI tests select Qt's offscreen platform by default; the application smoke test
starts the real executable, starts its API, and closes through the normal
asynchronous shutdown path. API tests use real clients, ephemeral loopback
ports, and request deadlines. See [developer workflow](documents/development.md)
for VS Code discovery and adding products or Core customizations.

The [architecture](documents/architecture.md) describes the limited internal
host contract, external APIs, ownership, and threading. The
[composition guide](documents/composition.md) describes future pinned component
repositories; this change does not split the monorepo.

## License

MIT. See [LICENSE](LICENSE).
