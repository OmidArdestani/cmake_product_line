#include "ToolController.h"
#include "ProductLineAPI/grpcapiserver.h"

#include <QCoreApplication>

#include <stdexcept>

namespace app {
namespace {
QString text(const char* source) { return QCoreApplication::translate("ToolController", source); }
}

ToolController::ToolController(ApplicationMenuSystem& menus, GrpcApiServer& api,
                               Reporter reporter, QObject* parent)
    : QObject(parent), menus_(menus), api_(api), report_(std::move(reporter))
{
    connect(&api_, &GrpcApiServer::stateChanged, this, [this] {
        syncApi();
        if (api_.state() == GrpcApiServer::State::Failed)
            report_(api_.lastError(), true);
        else if (api_.isRunning())
            report_(text(QT_TRANSLATE_NOOP("ToolController", "API listening on port %1.")).arg(api_.boundPort()), false);
        else if (api_.state() == GrpcApiServer::State::Stopped)
            report_(text(QT_TRANSLATE_NOOP("ToolController", "API stopped.")), false);
    });
}

void ToolController::addModule(pl::Module& module)
{
    const int index = modules_.size();
    const auto menu = static_cast<MenuId>(100 + index);
    const auto enabled = static_cast<ToolId>(1000 + index * 2);
    const auto run = static_cast<ToolId>(1001 + index * 2);
    const ModuleMenuActions actions{module.name(), menu, enabled, run, &module};
    modules_.append(actions);
    connect(&module, &pl::Module::stateChanged, this,
            [this, actions] { syncModule(actions); }, Qt::QueuedConnection);
}

void ToolController::addProductCommand(pl::MenuCommand command)
{
    if (command.id.isEmpty() || command.label.isEmpty() || !command.execute)
        throw std::invalid_argument("Product command requires an ID, label, and handler");
    if (interactions_.contains(command.id))
        throw std::logic_error("Product command IDs must be unique");
    interactions_.insert(command.id, std::move(command.execute));
    productActions_.append({QStringLiteral("Product"), std::move(command.label),
                           static_cast<ToolId>(nextActionId_++), std::move(command.id)});
}

void ToolController::toggleApi()
{
    if (api_.isActive())
        api_.stop();
    else
        api_.start();
}

void ToolController::syncApi()
{
    if (auto* action = menus_.action(ToolId::ToggleApi)) {
        const bool pending = api_.state() == GrpcApiServer::State::Starting
                          || api_.state() == GrpcApiServer::State::Stopping;
        action->setEnabled(!pending);
        const bool running = api_.isRunning();
        action->setText(running ? text(QT_TRANSLATE_NOOP("ToolController", "Stop API"))
                                : text(QT_TRANSLATE_NOOP("ToolController", "Run API")));
        action->setIcon(menus_.icon(running ? IconId::Stop : IconId::Run));
    }
}

void ToolController::setModuleEnabled(const ModuleMenuActions& actions, bool enabled)
{
    actions.module->setEnabled(enabled);
    syncModule(actions);
}

void ToolController::syncModule(const ModuleMenuActions& actions)
{
    const bool enabled = actions.module->isEnabled();
    if (auto* action = menus_.action(actions.enabledAction))
        action->setChecked(enabled);
    if (auto* action = menus_.action(actions.runAction))
        action->setEnabled(enabled);
}

void ToolController::runModule(const ModuleMenuActions& actions)
{
    syncModule(actions);
    if (!actions.module->isEnabled()) {
        report_(text(QT_TRANSLATE_NOOP("ToolController", "%1 is disabled. Enable it before running.")).arg(actions.name), true);
        return;
    }
    try {
        actions.module->run();
        report_(text(QT_TRANSLATE_NOOP("ToolController", "%1 completed successfully.")).arg(actions.name), false);
    } catch (const std::exception& error) {
        report_(text(QT_TRANSLATE_NOOP("ToolController", "%1 failed: %2")).arg(actions.name, QString::fromUtf8(error.what())), true);
    }
}

void ToolController::runInteraction(const QString& interactionId)
{
    const auto it = interactions_.constFind(interactionId);
    if (it == interactions_.cend()) {
        report_(text(QT_TRANSLATE_NOOP("ToolController", "Unknown product interaction: %1")).arg(interactionId), true);
        return;
    }
    try {
        it.value()();
        report_(text(QT_TRANSLATE_NOOP("ToolController", "Product interaction completed.")), false);
    } catch (const std::exception& error) {
        report_(text(QT_TRANSLATE_NOOP("ToolController", "Product interaction failed: %1")).arg(QString::fromUtf8(error.what())), true);
    }
}

} // namespace app
