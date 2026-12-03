#include "mainwindow.h"
#include "Menus/MenuIds.h"
#include <pl_core/product_factory.h>
#include "test_helpers.h"
#include <QLabel>

#include <QApplication>
#include <QMenu>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <gtest/gtest.h>

namespace {

QAction* command(MainWindow& window, app::ToolId id)
{
    const auto name = pl::gui::ActionKey{"app", id}.name();
    for (auto* menu : window.findChildren<QMenu*>())
        for (auto* action : menu->actions())
            if (action->objectName() == name)
                return action;
    return nullptr;
}

TEST(ProductMenus, HostPlacesProductModulesAndContent)
{
    auto product = pl::createProduct();
    GrpcApiServer::Config config;
    config.listenAddress = "127.0.0.1:0";
    MainWindow window(nullptr, config);
    ASSERT_TRUE(waitUntil([&] { return window.apiServer().isRunning(); }));
    EXPECT_EQ(window.windowTitle(), product->name());
    ASSERT_NE(window.centralWidget(), nullptr);
    EXPECT_EQ(window.centralWidget()->objectName(), QStringLiteral("productContent"));

    QStringList topLevelMenus;
    for (auto* action : window.menuBar()->actions())
        topLevelMenus.append(action->text());
    ASSERT_GE(topLevelMenus.size(), 6);
    EXPECT_EQ(topLevelMenus.mid(0, 4), (QStringList{"File", "Edit", "View", "Tools"}));
    EXPECT_EQ(topLevelMenus.last(), QStringLiteral("Help"));
    EXPECT_EQ(topLevelMenus.size(), product->modules().size() + 6);

    const auto modules = product->modules();
    for (int i = 0; i < modules.size(); ++i) {
        auto* module = modules.at(i);
        const auto menuName = module->name();
        EXPECT_TRUE(topLevelMenus.contains(menuName));
        const auto enabledId = static_cast<app::ToolId>(1000 + i * 2);
        const auto runId = static_cast<app::ToolId>(1001 + i * 2);
        auto* enabled = command(window, enabledId);
        auto* run = command(window, runId);
        ASSERT_NE(enabled, nullptr);
        ASSERT_NE(run, nullptr);
        EXPECT_FALSE(enabled->isChecked());
        EXPECT_FALSE(run->isEnabled());
        enabled->trigger();
        EXPECT_TRUE(enabled->isChecked());
        EXPECT_TRUE(run->isEnabled());
        run->trigger();
        EXPECT_EQ(window.statusBar()->currentMessage(), module->name() + QStringLiteral(" completed successfully."));
    }
}

TEST(ProductMenus, ProductCommandChangesItsOwnContent)
{
    GrpcApiServer::Config config;
    config.listenAddress = "127.0.0.1:0";
    MainWindow window(nullptr, config);
    ASSERT_TRUE(waitUntil([&] { return window.apiServer().isRunning(); }));
    QMenu* productMenu = nullptr;
    for (auto* menu : window.findChildren<QMenu*>())
        if (menu->title() == QStringLiteral("Product"))
            productMenu = menu;
    ASSERT_NE(productMenu, nullptr);
    ASSERT_EQ(productMenu->actions().size(), 1);
    productMenu->actions().first()->trigger();
    EXPECT_EQ(window.statusBar()->currentMessage(), QStringLiteral("Product interaction completed."));
    EXPECT_TRUE(window.findChild<QLabel*>("productHeading")->text().contains("module controls"));
}

TEST(ProductMenus, ApiToggleAndToolbarRemainFunctional)
{
    GrpcApiServer::Config config;
    config.listenAddress = "127.0.0.1:0";
    MainWindow window(nullptr, config);
    ASSERT_TRUE(waitUntil([&] { return window.apiServer().isRunning(); }));
    auto* api = command(window, app::ToolId::ToggleApi);
    auto* toolbar = window.findChild<QToolBar*>("toolsToolbar");
    ASSERT_NE(api, nullptr);
    ASSERT_NE(toolbar, nullptr);
    auto* button = qobject_cast<QToolButton*>(toolbar->widgetForAction(api));
    ASSERT_NE(button, nullptr);
    EXPECT_EQ(api->text(), QStringLiteral("Stop API"));
    button->click();
    ASSERT_TRUE(waitUntil([&] { return !window.apiServer().isActive(); }));
    EXPECT_EQ(api->text(), QStringLiteral("Run API"));
    api->trigger();
    ASSERT_TRUE(waitUntil([&] { return window.apiServer().isRunning(); }));
    EXPECT_EQ(api->text(), QStringLiteral("Stop API"));
}

} // namespace
