#include <pl_core/product_factory.h>
#include <Product_1/modules.h>
#include <product.grpc.pb.h>
#include <QLabel>
#include <QPointer>
#include <QVBoxLayout>

#include <memory>

namespace {

using product1::ProductModule;

class ProductImplementation;

class ProductService final : public plapi::product1::ProductApi::Service
{
public:
    explicit ProductService(ProductImplementation* product) : product_(product) {}

    grpc::Status GetProductInfo(grpc::ServerContext*,
                                const plapi::product1::ProductInfoRequest*,
                                plapi::product1::ProductInfoReply* reply) override;
    grpc::Status SetModuleEnabled(grpc::ServerContext*,
                                  const plapi::product1::SetModuleEnabledRequest* request,
                                  plapi::product1::SetModuleEnabledReply* reply) override;
    grpc::Status RunModule(grpc::ServerContext*,
                           const plapi::product1::RunModuleRequest* request,
                           plapi::product1::RunModuleReply* reply) override;

private:
    ProductImplementation* product_;
};

class ProductImplementation final : public pl::Product
{
public:
    ProductImplementation()
        : Product(QStringLiteral("Product_1"), QStringLiteral("Product 1"))
        , service_(std::make_unique<ProductService>(this))
    {
        addModule<ProductModule<pl::CoreModule1>>();
        addModule<ProductModule<pl::CoreModule2>>();
    }

    void registerServices(pl::IServiceRegistrar& registrar) override
    {
        registrar.addService(*service_);
    }

    void contributeUi(pl::IApplication& application) override
    {
        auto view = std::make_unique<QWidget>();
        view->setObjectName(QStringLiteral("productContent"));
        auto* layout = new QVBoxLayout(view.get());
        auto* heading = new QLabel(name(), view.get());
        heading->setObjectName(QStringLiteral("productHeading"));
        layout->addWidget(heading);
        for (auto* module : modules()) {
            auto* status = new QLabel(view.get());
            status->setObjectName(module->id() + QStringLiteral("Status"));
            const auto update = [status, module] {
                status->setText(QStringLiteral("%1: %2; runs: %3")
                    .arg(module->name(), module->isEnabled() ? QStringLiteral("enabled")
                                                            : QStringLiteral("disabled"))
                    .arg(module->runCount()));
            };
            update();
            // gRPC handlers emit on worker threads. The receiver owns this
            // connection, so queued calls disappear when its widget is deleted.
            QObject::connect(module, &pl::Module::stateChanged, status, update, Qt::QueuedConnection);
            layout->addWidget(status);
        }
        layout->addStretch();
        application.setMainContent(std::move(view));
        application.addProductCommand({
            QStringLiteral("product-info"), QStringLiteral("About Product 1"),
            [heading = QPointer<QLabel>(heading), title = name()] {
                if (heading)
                    heading->setText(title + QStringLiteral(" — module controls are in the menus and toolbar."));
            }
        });
    }

private:
    std::unique_ptr<ProductService> service_;
};

grpc::Status ProductService::GetProductInfo(
    grpc::ServerContext*, const plapi::product1::ProductInfoRequest*,
    plapi::product1::ProductInfoReply* reply)
{
    reply->set_id(product_->id().toStdString());
    reply->set_name(product_->name().toStdString());
    for (auto* module : product_->modules())
        reply->add_module_ids(module->id().toStdString());
    return grpc::Status::OK;
}

grpc::Status ProductService::RunModule(
    grpc::ServerContext*, const plapi::product1::RunModuleRequest* request,
    plapi::product1::RunModuleReply* reply)
{
    for (auto* module : product_->modules()) {
        if (module->id() != QString::fromStdString(request->module_id()))
            continue;
        try {
            module->run();
        } catch (const pl::ModuleDisabled& error) {
            return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, error.what());
        } catch (const std::exception& error) {
            return grpc::Status(grpc::StatusCode::INTERNAL, error.what());
        }
        reply->mutable_result()->set_module_id(module->id().toStdString());
        reply->mutable_result()->set_message("Module run completed");
        return grpc::Status::OK;
    }
    return grpc::Status(grpc::StatusCode::NOT_FOUND, "Unknown product module");
}

grpc::Status ProductService::SetModuleEnabled(
    grpc::ServerContext*, const plapi::product1::SetModuleEnabledRequest* request,
    plapi::product1::SetModuleEnabledReply* reply)
{
    for (auto* module : product_->modules()) {
        if (module->id() != QString::fromStdString(request->module_id()))
            continue;
        module->setEnabled(request->enabled());
        reply->mutable_result()->set_module_id(module->id().toStdString());
        reply->mutable_result()->set_message("Module state updated");
        return grpc::Status::OK;
    }
    return grpc::Status(grpc::StatusCode::NOT_FOUND, "Unknown product module");
}

} // namespace

std::unique_ptr<pl::IProduct> pl::createProduct()
{
    return std::make_unique<ProductImplementation>();
}
