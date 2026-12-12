#pragma once

#include "Menus/MenuIds.h"
#include <pl_core/product.h>

#include <QHash>
#include <QObject>

#include <functional>

class GrpcApiServer;

namespace app {

struct ModuleMenuActions
{
    QString name;
    MenuId menu;
    ToolId enabledAction;
    ToolId runAction;
    pl::Module* module = nullptr;
};

struct ProductMenuAction
{
    QString menu;
    QString label;
    ToolId action;
    QString interactionId;
};

class ToolController final : public QObject
{
public:
    using Reporter = std::function<void(const QString&, bool error)>;
    ToolController(ApplicationMenuSystem& menus, GrpcApiServer& api,
                   Reporter reporter, QObject* parent = nullptr);

    const QVector<ModuleMenuActions>& modules() const { return modules_; }
    const QVector<ProductMenuAction>& productActions() const { return productActions_; }
    void addModule(pl::Module& module);
    void addProductCommand(pl::MenuCommand command);

    void toggleApi();
    void syncApi();
    void setModuleEnabled(const ModuleMenuActions& actions, bool enabled);
    void syncModule(const ModuleMenuActions& actions);
    void runModule(const ModuleMenuActions& actions);
    void runInteraction(const QString& interactionId);

private:
    ApplicationMenuSystem& menus_;
    GrpcApiServer& api_;
    Reporter report_;
    QVector<ModuleMenuActions> modules_;
    QVector<ProductMenuAction> productActions_;
    QHash<QString, std::function<void()>> interactions_;
    int nextActionId_ = 5000;
};

} // namespace app
