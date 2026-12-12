# Product 5

Select with `-DPRODUCT_NAME=Product_5` or preset `product-5`. This product
retains modules `module1`, `module3`, `module4`, in that order. Product module subclasses add the
`Product_5` name prefix while retaining Core's enable/run behavior. All modules
start disabled. The main view shows their state and run counts; host menus and
toolbar provide enable/run commands. **About Product 5** updates the view's
heading with usage information.

## External API

The schema is [`../api/product.proto`](../api/product.proto); service behavior
is implemented in `src/Product.cpp`. Generated headers and sources belong to
`Product_5_api`, in the build tree. External clients can generate their own
bindings from the schema plus Core's `api/module.proto`. The wire package is
`plapi.product5` and the service is `plapi.product5.ProductApi`.

| RPC | Request | Successful reply | Errors |
|---|---|---|---|
| `GetProductInfo` | Empty `ProductInfoRequest` | ID `Product_5`, name `Product 5`, ordered `module_ids` | No application-level errors |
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
cmake --preset product-5
cmake --build --preset product-5
ctest --preset product-5
ctest --test-dir build/product-5 -R '^Product_5\.ProductApi\.' --output-on-failure
```

`Product_5Tests` checks module composition, the product's Core customization,
UI ownership/commands, and queued worker notifications. `Product_5ApiTests`
uses an actual loopback server/client for identity, success/error behavior, and
concurrent calls. Neither test executable is part of the production application.
