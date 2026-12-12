#include "mainwindow.h"
#include "test_helpers.h"
#include <pl_core/product_factory.h>
#include <product.grpc.pb.h>
#include <grpcpp/grpcpp.h>
#include <gtest/gtest.h>
#include <QLabel>
#include <QTimer>
#include <atomic>
#include <chrono>
#include <future>

namespace {
namespace api = PL_TEST_PRODUCT_NAMESPACE;

GrpcApiServer::Config ephemeral()
{
    GrpcApiServer::Config config;
    config.listenAddress = "127.0.0.1:0";
    config.shutdownGrace = std::chrono::milliseconds(50);
    return config;
}

TEST(ServerLifecycle, StartsStopsAndRestartsOnAnEphemeralPort)
{
    auto product = pl::createProduct();
    GrpcApiServer server(*product, ephemeral());
    for (int cycle = 0; cycle < 2; ++cycle) {
        server.start();
        server.start(); // idempotent while pending/running
        ASSERT_TRUE(waitUntil([&] { return server.isRunning(); })) << server.lastError().toStdString();
        EXPECT_GT(server.boundPort(), 0);
        server.stop();
        EXPECT_EQ(server.state(), GrpcApiServer::State::Stopping);
        ASSERT_TRUE(waitUntil([&] { return !server.isActive(); }));
        EXPECT_EQ(server.state(), GrpcApiServer::State::Stopped);
        EXPECT_EQ(server.boundPort(), 0);
        server.stop();
    }
}

TEST(ServerLifecycle, ReportsBindFailureAndCanRetryAfterThePortIsReleased)
{
    auto product1 = pl::createProduct();
    auto product2 = pl::createProduct();
    GrpcApiServer first(*product1, ephemeral());
    first.start();
    ASSERT_TRUE(waitUntil([&] { return first.isRunning(); }));
    auto config = ephemeral();
    config.listenAddress = "127.0.0.1:" + std::to_string(first.boundPort());
    GrpcApiServer second(*product2, config);
    second.start();
    ASSERT_TRUE(waitUntil([&] { return !second.isActive(); }));
    EXPECT_EQ(second.state(), GrpcApiServer::State::Failed);
    EXPECT_TRUE(second.lastError().contains(QString::fromStdString(config.listenAddress)));
    first.stop();
    ASSERT_TRUE(waitUntil([&] { return !first.isActive(); }));
    second.start();
    ASSERT_TRUE(waitUntil([&] { return second.isRunning(); }));
    second.stop();
    ASSERT_TRUE(waitUntil([&] { return !second.isActive(); }));
}

class SlowProduct final : public pl::Product
{
public:
    SlowProduct() : Product("SlowTestProduct", "Slow test product") {}
    class Service final : public api::ProductApi::Service
    {
    public:
        std::atomic_bool entered{false};
        std::atomic_bool exited{false};
        grpc::Status RunModule(grpc::ServerContext* context, const api::RunModuleRequest*,
                               api::RunModuleReply*) override
        {
            entered = true;
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);
            while (!context->IsCancelled() && std::chrono::steady_clock::now() < deadline)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            exited = true;
            return {grpc::StatusCode::CANCELLED, "Server stopping"};
        }
        ~Service() override { EXPECT_TRUE(!entered.load() || exited.load()); }
    } service;
    void contributeUi(pl::IApplication&) override {}
    void registerServices(pl::IServiceRegistrar& registrar) override { registrar.addService(service); }
};

TEST(ServerLifecycle, InFlightRpcDrainsWhileQtRemainsResponsive)
{
    SlowProduct product;
    GrpcApiServer server(product, ephemeral());
    server.start();
    ASSERT_TRUE(waitUntil([&] { return server.isRunning(); }));
    auto stub = api::ProductApi::NewStub(grpc::CreateChannel(
        "127.0.0.1:" + std::to_string(server.boundPort()), grpc::InsecureChannelCredentials()));
    auto request = std::async(std::launch::async, [&] {
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));
        api::RunModuleRequest input;
        api::RunModuleReply output;
        return stub->RunModule(&context, input, &output);
    });
    ASSERT_TRUE(waitUntil([&] { return product.service.entered.load(); }));
    int ticks = 0;
    QTimer heartbeat;
    QObject::connect(&heartbeat, &QTimer::timeout, [&] { ++ticks; });
    heartbeat.start(1);
    server.stop();
    EXPECT_EQ(server.state(), GrpcApiServer::State::Stopping);
    ASSERT_TRUE(waitUntil([&] { return !server.isActive(); }));
    EXPECT_GT(ticks, 0);
    EXPECT_TRUE(product.service.exited.load());
    EXPECT_FALSE(request.get().ok());
}

TEST(ApplicationLifecycle, ClosingDuringStartupCompletesCleanly)
{
    MainWindow window(nullptr, ephemeral());
    window.show();
    window.close();
    ASSERT_TRUE(waitUntil([&] { return !window.apiServer().isActive() && !window.isVisible(); }));
    EXPECT_EQ(window.apiServer().state(), GrpcApiServer::State::Stopped);
}

TEST(ApplicationLifecycle, RpcUpdatesBothProductContentAndHostCommands)
{
    MainWindow window(nullptr, ephemeral());
    ASSERT_TRUE(waitUntil([&] { return window.apiServer().isRunning(); }));
    auto stub = api::ProductApi::NewStub(grpc::CreateChannel(
        "127.0.0.1:" + std::to_string(window.apiServer().boundPort()), grpc::InsecureChannelCredentials()));
    auto product = pl::createProduct();
    auto* status = window.findChild<QLabel*>(product->modules().first()->id() + "Status");
    ASSERT_NE(status, nullptr);
    QAction* enabled = nullptr;
    const auto actionName = pl::gui::ActionKey{"app", app::ToolId::ModuleActionStart}.name();
    for (auto* menu : window.findChildren<QMenu*>())
        for (auto* action : menu->actions())
            if (action->objectName() == actionName)
                enabled = action;
    ASSERT_NE(enabled, nullptr);
    EXPECT_FALSE(enabled->isChecked());
    api::SetModuleEnabledRequest input;
    input.set_module_id(product->modules().first()->id().toStdString());
    input.set_enabled(true);
    api::SetModuleEnabledReply output;
    grpc::ClientContext context;
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(3));
    ASSERT_TRUE(stub->SetModuleEnabled(&context, input, &output).ok());
    ASSERT_TRUE(waitUntil([&] { return enabled->isChecked() && status->text().contains("enabled; runs:"); }));
    window.close();
    ASSERT_TRUE(waitUntil([&] { return !window.apiServer().isActive(); }));
}
} // namespace
