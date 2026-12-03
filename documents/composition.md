# Future separately versioned components

Today this is a monorepo. Root CMake owns product selection, dependency policy,
and the common application; it composes local `libs/pl_core` and exactly one
`products/<Name>`. No component repositories have been created by this refactor.

The component boundary is expressed as targets: `PLCore::Core`,
`PLCore::Protocol`, and each product's static library plus its `<Name>_api`.
Products use no `CMAKE_SOURCE_DIR` paths or sibling source assumptions. Core's
shared schema source path is obtained from the protocol target. Build and test
sources are local to their component. The current delivery model is **source
composition**, not an installed/exported SDK; install rules, package config
files, and a binary ABI compatibility policy would be separate work.

A future composition repository can supply Qt, gRPC/Protobuf, and GoogleTest
once, then include separately checked-out Core and selected-product sources.
Keep one dependency provider and mutually compatible pinned revisions to avoid
multiple runtimes or mismatched generated code. Each component's tests consume
`BUILD_TESTING` from the composition build and require the GoogleTest targets
when enabled. Preserve Core's test-support targets for product tests.

## Pinned Git submodules

After creating and migrating the real component repositories:

```sh
# Substitute your actual repository URLs and approved commit IDs.
git submodule add <PLCore-repository-url> components/PLCore
git -C components/PLCore checkout <PLCore-full-commit-id>
git submodule add <selected-product-repository-url> components/Product_1
git -C components/Product_1 checkout <product-full-commit-id>
# Commit the .gitmodules changes and these gitlink revisions in the composition repository.
```

Replace the local Core/product `add_subdirectory` calls in that composition
root with:

```cmake
add_subdirectory(components/PLCore)
add_subdirectory(components/Product_1)
add_library(ProductLine::SelectedProduct ALIAS Product_1)
add_subdirectory(board_application)
```

Keep validation of `PRODUCT_NAME` and a deliberate name-to-source mapping for
each supported product. The composition commit pins the combination; consumers
run `git submodule update --init --recursive`. Do not track moving branches as
an implicit release policy.

## Pinned FetchContent

Alternatively, after dependencies and selection have been configured, replace
the two local subdirectory calls with the following pattern. URLs and full
commit hashes below are placeholders for repositories that do not yet exist.

```cmake
include(FetchContent)
FetchContent_Declare(plcore
    GIT_REPOSITORY <PLCore-repository-url>
    GIT_TAG <PLCore-full-commit-id>)
FetchContent_MakeAvailable(plcore)

# Use the selected product's explicit URL/revision from a reviewed manifest.
FetchContent_Declare(selected_product
    GIT_REPOSITORY <selected-product-repository-url>
    GIT_TAG <product-full-commit-id>)
FetchContent_MakeAvailable(selected_product)
add_library(ProductLine::SelectedProduct ALIAS ${PRODUCT_NAME})
add_subdirectory(board_application)
```

Core must be made available before the product. Test each proposed combination
in the composition build before advancing pins. FetchContent's
`FETCHCONTENT_SOURCE_DIR_PLCORE` / `FETCHCONTENT_SOURCE_DIR_SELECTED_PRODUCT`
can point to local checkouts for development; release/CI builds should use the
recorded pins. Core and product headers describe a source contract, not a
promise of stable C++ binary compatibility between different compiler/Qt builds.
