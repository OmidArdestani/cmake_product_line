# Product 3

Select with `-DPRODUCT_NAME=Product_3` or preset `product-3`. This product
retains modules `module2`, `module3`, `module4`, in that order. Product module subclasses add the
`Product_3` name prefix while retaining Core's enable/run behavior. All modules
start disabled. The main view shows their state and run counts; host menus and
toolbar provide enable/run commands. **About Product 3** updates the view's
heading with usage information.

## External API

The schema is [`../api/product.proto`](../api/product.proto); service behavior
is implemented in `src/Product.cpp`. Generated headers and sources belong to
`Product_3_api`, in the build tree. External clients can generate their own
bindings from the schema plus Core's `api/module.proto`. The wire package is
`plapi.product3` and the service is `plapi.product3.ProductApi`.

| RPC | Request | Successful reply | Errors |
|---|---|---|---|
| `GetProductInfo` | Empty `ProductInfoRequest` | ID `Product_3`, name `Product 3`, ordered `module_ids` | No application-level errors |
| `SetModuleEnabled` | `module_id`, `enabled` boolean | `result.module_id`, message `Module state updated` | `NOT_FOUND` for unknown/empty ID |
| `RunModule` | `module_id` | `result.module_id`, message `Module run completed`; increments run count | `NOT_FOUND`, `FAILED_PRECONDITION` when disabled, `INTERNAL` for unexpected run errors |

`result` is the shared `plapi.ModuleResult` message. Enable a module before
running it. Repeating enable/disable is safe. Module changes are thread-safe and
queue view/menu refreshes on the Qt thread; a successful RPC confirms the state
mutation, not that Qt has painted a frame. Data is in memory for the application
session; there is no persistence.

The host automatically starts this service inside `board_application`, on
`127.0.0.1:50051` by default. Use `--api-address` to change the endpoint. Calls
use the ordinary gRPC transport; clients should set deadlines. No reflection,
authentication, or TLS is configured. Service objects belong to this product,
and the host drains/stops the server before destroying them. See
[server lifecycle](../../../documents/architecture.md#in-process-grpc-lifecycle).

## Build and test

From the repository root (add `-DCMAKE_PREFIX_PATH=/path/to/Qt` as needed):

```sh
cmake --preset product-3
cmake --build --preset product-3
ctest --preset product-3
ctest --test-dir build/product-3 -R '^Product_3\.ProductApi\.' --output-on-failure
```

`Product_3Tests` checks module composition, the product's Core customization,
UI ownership/commands, and queued worker notifications. `Product_3ApiTests`
uses an actual loopback server/client for identity, success/error behavior, and
concurrent calls. Neither test executable is part of the production application.
