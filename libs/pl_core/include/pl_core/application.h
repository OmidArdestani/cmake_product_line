#pragma once

#include <QString>
#include <QWidget>
#include <functional>
#include <memory>

namespace pl {

struct MenuCommand
{
    QString id;
    QString label;
    std::function<void()> execute;
};

// UI-thread-only, used once during product attachment, before starting RPCs.
// The host chooses placement and owns the widget and callbacks. It destroys
// both before the product. No access to the shell or main window is exposed.
class IApplication
{
public:
    virtual ~IApplication() = default;
    virtual void setMainContent(std::unique_ptr<QWidget> content) = 0;
    virtual void addProductCommand(MenuCommand command) = 0;
};

} // namespace pl
