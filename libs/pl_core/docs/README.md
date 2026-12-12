# Shared Core

`PLCore::Core` (`pl_core`, static) owns internal host contracts, shared module
bases, and the existing menu/icon system. Its public headers are under
`include/pl_core` and `include/MenuSystem`. It depends on Qt and C++17, with
thread-safe module state and UI-thread-only menu facilities.

`PLCore::Protocol` (`pl_core_protocol`, static) separately generates the shared
`plapi.ModuleResult` wire message from `api/module.proto`. Products import that
message; internal Core headers do not expose generated types or gRPC headers.

Core-local tests exercise modules and the menu/icon infrastructure. The Qt
console/GUI GoogleTest entry points are shared by product and host tests.
See [architecture](../../../documents/architecture.md) and
[component composition](../../../documents/composition.md).
