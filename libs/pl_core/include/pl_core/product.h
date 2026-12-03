#pragma once

#include "application.h"
#include "module.h"
#include <QVector>
#include <memory>
#include <utility>
#include <vector>

namespace grpc { class Service; }

namespace pl {

// Registration borrows services; the product owns them until the host has
// completely stopped its server. This contract exposes no generated types.
class IServiceRegistrar
{
public:
    virtual ~IServiceRegistrar() = default;
    virtual void addService(grpc::Service& service) = 0;
};

class IProduct
{
public:
    virtual ~IProduct() = default;
    virtual QString id() const = 0;
    virtual QString name() const = 0;
    // Stable, borrowed modules, owned by the product for its entire lifetime.
    virtual QVector<Module*> modules() const = 0;
    virtual void contributeUi(IApplication& application) = 0;
    // Called on the server worker, before it begins accepting requests.
    virtual void registerServices(IServiceRegistrar& registrar) = 0;
};

class Product : public IProduct
{
public:
    Product(QString id, QString name)
        : id_(std::move(id)), name_(std::move(name)) {}

    QString id() const override { return id_; }
    QString name() const override { return name_; }

    QVector<Module*> modules() const override
    {
        QVector<Module*> result;
        result.reserve(static_cast<int>(modules_.size()));
        for (const auto& module : modules_)
            result.append(module.get());
        return result;
    }

protected:
    // Only use during construction, before publishing the product to threads.
    template<class ModuleType, class... Args>
    ModuleType& addModule(Args&&... args)
    {
        auto module = std::make_unique<ModuleType>(std::forward<Args>(args)...);
        auto& reference = *module;
        modules_.push_back(std::move(module));
        return reference;
    }

private:
    const QString id_;
    const QString name_;
    std::vector<std::unique_ptr<Module>> modules_;
};

} // namespace pl
