#include <pl_core/product_factory.h>
#include <product.grpc.pb.h>
#include <grpcpp/grpcpp.h>
#include <gtest/gtest.h>
#include <chrono>
#include <thread>

namespace {
namespace api = plapi::product3;

class Registrar final : public pl::IServiceRegistrar
{
public:
    explicit Registrar(grpc::ServerBuilder& builder) : builder_(builder) {}
    void addService(grpc::Service& service) override { builder_.RegisterService(&service); ++count; }
    int count = 0;
private:
    grpc::ServerBuilder& builder_;
};

class ProductApi : public ::testing::Test
{
protected:
    std::unique_ptr<pl::IProduct> product = pl::createProduct();
    std::unique_ptr<grpc::Server> server;
    std::unique_ptr<api::ProductApi::Stub> stub;

    void SetUp() override
    {
        int port = 0;
        grpc::ServerBuilder builder;
        builder.AddListeningPort("127.0.0.1:0", grpc::InsecureServerCredentials(), &port);
        Registrar registrar(builder);
        product->registerServices(registrar);
        ASSERT_EQ(registrar.count, 1);
        server = builder.BuildAndStart();
        ASSERT_NE(server, nullptr);
        ASSERT_GT(port, 0);
        stub = api::ProductApi::NewStub(grpc::CreateChannel(
            "127.0.0.1:" + std::to_string(port), grpc::InsecureChannelCredentials()));
    }
    void TearDown() override
    {
        if (server) {
            server->Shutdown(std::chrono::system_clock::now() + std::chrono::seconds(1));
            server->Wait();
        }
    }
    grpc::Status enable(const std::string& id, bool value)
    {
        api::SetModuleEnabledRequest request;
        request.set_module_id(id);
        request.set_enabled(value);
        api::SetModuleEnabledReply reply;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(3));
        return stub->SetModuleEnabled(&context, request, &reply);
    }
    grpc::Status run(const std::string& id)
    {
        api::RunModuleRequest request;
        request.set_module_id(id);
        api::RunModuleReply reply;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(3));
        auto status = stub->RunModule(&context, request, &reply);
        if (status.ok()) {
            EXPECT_EQ(reply.result().module_id(), id);
            EXPECT_EQ(reply.result().message(), "Module run completed");
        }
        return status;
    }
};

TEST_F(ProductApi, ReportsProductIdentityAndModulesOverClient)
{
    api::ProductInfoRequest request;
    api::ProductInfoReply reply;
    grpc::ClientContext context;
    context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(3));
    const auto status = stub->GetProductInfo(&context, request, &reply);
    ASSERT_TRUE(status.ok()) << status.error_message();
    EXPECT_EQ(reply.id(), "Product_3");
    EXPECT_EQ(reply.name(), "Product 3");
    ASSERT_EQ(reply.module_ids_size(), product->modules().size());
    for (int j = 0; j < reply.module_ids_size(); ++j)
        EXPECT_EQ(reply.module_ids(j), product->modules()[j]->id().toStdString());
}

TEST_F(ProductApi, EnablesRunsAndDisablesEveryConfiguredModule)
{
    for (auto* module : product->modules()) {
        const auto id = module->id().toStdString();
        EXPECT_EQ(run(id).error_code(), grpc::StatusCode::FAILED_PRECONDITION);
        ASSERT_TRUE(enable(id, true).ok());
        ASSERT_TRUE(run(id).ok());
        EXPECT_EQ(module->runCount(), 1u);
        ASSERT_TRUE(enable(id, false).ok());
        EXPECT_EQ(run(id).error_code(), grpc::StatusCode::FAILED_PRECONDITION);
        EXPECT_EQ(module->runCount(), 1u);
    }
}

TEST_F(ProductApi, RejectsUnknownAndEmptyModuleIds)
{
    for (const auto& id : {"missing", ""}) {
        EXPECT_EQ(run(id).error_code(), grpc::StatusCode::NOT_FOUND);
        EXPECT_EQ(enable(id, true).error_code(), grpc::StatusCode::NOT_FOUND);
    }
}

TEST_F(ProductApi, ConcurrentClientsAndLocalCommandsShareSafeState)
{
    auto* module = product->modules().first();
    const auto id = module->id().toStdString();
    ASSERT_TRUE(enable(id, true).ok());
    std::thread client([&] { for (int n = 0; n < 20; ++n) EXPECT_TRUE(run(id).ok()); });
    for (int n = 0; n < 20; ++n)
        module->run();
    client.join();
    EXPECT_EQ(module->runCount(), 40u);
}
} // namespace
