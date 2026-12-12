# Architecture and lifetime

## Composition and boundaries

The root selects one `PRODUCT_NAME`, then adds dependencies, Core, the selected
product, and the application. `board_application` is the only production
executable. `board_host` is a static implementation library reused by host tests;
it contains the common shell. `PLCore::Core` and `ProductLine::SelectedProduct`
are its Core and product dependencies. The selected static product defines
`pl::createProduct()` declared in `pl_core/product_factory.h`. A direct symbol
reference makes the factory independent of archive registration/linker behavior.

`PLCore::Core` contains stable C++ contracts, the existing module bases, and the
existing menu/icon infrastructure. Public headers are in `include/`; source
paths and generated headers are not Core's public includes. Module naming
customizations stay in `products/Product_N/include/Product_N/modules.h`.
Each product's composition, view, and service behavior stay in its `src/`.
The existing name-only customizations and module combinations are retained;
there are no added product variants or placeholder business operations.

There are two separate kinds of API:

| Interface | Consumers | Representation |
|---|---|---|
| `IProduct`, `IApplication`, `IServiceRegistrar` | Host and selected product in one process | C++ in Core |
| `Product_N_api` | Product service implementation and external clients | Product-owned `.proto`, generated Protobuf/gRPC |
| `PLCore::Protocol` | Product wire schemas | Shared `plapi.ModuleResult` message |

The shared wire message remains unchanged and has its own target. It is not a
Core service and is not exposed by the internal Core target. Product schemas
retain their package names and message field numbers. Each product's API
CMake generates its own `product.pb.*` and `product.grpc.pb.*` in its build
subdirectory. It gets the common schema path from `PLCore::Protocol`'s
`PL_PROTO_SOURCE_DIR` property, never from a sibling/root source path.

Product implementation targets link their API **privately**. Static linking
still brings the necessary API objects into the final executable, but the
application source has no dependency on product-specific generated classes or
include directories. Only client-facing tests explicitly link the API target.

## Controlled UI contributions

`MainWindow` owns its menu bar, toolbar, status bar, overall layout, and window
configuration. It implements `IApplication` privately and calls the selected
product's `contributeUi()` once during construction, before starting RPCs.
The host interface accepts only:

- `setMainContent(std::unique_ptr<QWidget>)`: one unparented product view. The
  host takes ownership and installs it as central content.
- `addProductCommand(MenuCommand)`: a nonempty unique ID, label, and callable.
  The host places it in its Product menu and toolbar using the existing menu
  system. A product cannot replace File/Tools/Help or choose shell widgets.

No `QMainWindow` pointer, generic window callback, or visitor is passed to the
product. Contributions are accepted only during attachment. These are design
boundaries between trusted in-process components, not a sandbox for untrusted
Qt code. Product commands execute on the Qt thread; failures are caught and
reported by `ToolController`. Long operations should be delegated to product
workers, with completion queued back to the view.

The host discovers the product's borrowed `Module*` list to construct its
standard enable/run controls. Product views show each module's state/run count;
the About command updates the product's own heading. Module objects and the
module list remain stable after construction.

## Threading and state

Core module enable/run mutations are synchronized. A run atomically checks
whether the module is enabled and increments the run count under a mutex;
a disabled run throws `ModuleDisabled`. Atomic getters allow UI/RPC readers.
Product service methods map disabled runs to `FAILED_PRECONDITION`, unknown
IDs to `NOT_FOUND`, and unexpected run exceptions to `INTERNAL`.

Mutations emit `Module::stateChanged()`. The host and product view use explicit
`Qt::QueuedConnection` with a UI receiver context. They read current state when
the event is delivered, so concurrent worker emission order cannot apply stale
signal values. Destroying the receiver disconnects it and discards queued
updates. RPC handlers never access widgets or wait for a UI callback. See
[Qt's thread and QObject documentation](https://doc.qt.io/qt-6/threads-qobject.html).

## In-process gRPC lifecycle

`GrpcApiServer` belongs to the host and borrows the product. It supplies a narrow
registrar to `IProduct::registerServices()`: products can register one or more
owned `grpc::Service` objects but cannot configure ports, credentials, or start
another server through this interface. Empty or duplicate registrations fail.
Services must remain alive until shutdown has fully completed. Registration runs
on the server worker and must not use widgets.

State transitions are `Stopped → Starting → Running → Stopping → Stopped`.
Startup failure transitions to `Failed`; retry goes through `Starting` again.
Start/stop requests and state queries are UI-thread operations. Startup,
registration, binding, deadline-based shutdown, and `Server::Wait()` run on a
worker. Results return through queued Qt callbacks. The host disables the API
toggle while a transition is pending. Repeated start/stop requests are safe.
Port sharing is disabled so an occupied listening port produces a clear error.

The host binds `127.0.0.1:50051` by default and accepts `--api-address`.
Credentials are currently insecure (no authentication or TLS); the default is
for local clients. Deliberate non-loopback deployment needs an appropriate
transport/authentication design in the host. Reflection and a separate server
executable are not enabled.

Window close requests shutdown and leaves the Qt event loop running. The host
accepts the close only after the worker has drained calls and released the
server. The shutdown grace period is two seconds (`GrpcApiServer::Config`);
after the deadline gRPC cancels active calls. Cancellation is cooperative:
future long-running handlers must check `ServerContext::IsCancelled()` and
return. A deadline cannot kill arbitrary stuck C++ code. See
[gRPC graceful shutdown](https://grpc.io/docs/guides/server-graceful-stop/).

Destruction order is server worker/server, command controller and menus, central
view, then product (services and modules). Normal close never waits for gRPC on
the UI thread. A defensive destructor joins the worker if the window is forcibly
deleted or process shutdown bypasses close; this preserves service lifetime but
can wait for outstanding handlers. Call `close()` for the asynchronous path.
