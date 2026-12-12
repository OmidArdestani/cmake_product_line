# Host menus and product UI extensions

The existing menu/icon system lives in `libs/pl_core/include/MenuSystem` and
is compiled into `PLCore::Core`. One ordered definition in
`src/Menus/ApplicationMenus.cpp` creates the common File/Edit/View/Tools/Help
menus and toolbar. Menu and toolbar entries share their `QAction`. Stable IDs
keep dispatch independent of labels; `retranslate()` refreshes labels.

`MainWindow` constructs the selected product through `pl::createProduct()` and
calls `contributeUi(IApplication&)`. The host accepts one unparented content
widget, plus uniquely identified product commands. It owns placement, menus,
widget lifetimes, and command dispatch. Products receive no raw window and no
visitor/customization callback.

```cpp
void ProductImplementation::contributeUi(pl::IApplication& host)
{
    auto view = std::make_unique<QWidget>();
    auto* layout = new QVBoxLayout(view.get());
    auto* heading = new QLabel(name(), view.get());
    layout->addWidget(heading);
    host.setMainContent(std::move(view));
    host.addProductCommand({"refresh", "Refresh",
        [heading = QPointer<QLabel>(heading)] {
            if (heading)
                heading->setText(QStringLiteral("Refreshed"));
        }});
}
```

Contributions run once on the UI thread before server startup. The host adds
commands to its Product menu/toolbar. Empty IDs, empty labels, missing handlers,
and duplicate IDs are rejected. Callback exceptions are reported in the status
bar. Modules provide their standard enabled/run controls through the host.
Product commands and views are destroyed before product logic.

Workers must not use widgets directly. Connect module notifications using
`Qt::QueuedConnection` and the receiving widget/controller as context; read the
latest module state on delivery. The application uses the same pattern to
refresh enable/run actions after RPC changes. See the
[architecture](../../documents/architecture.md) for complete lifetime rules.
