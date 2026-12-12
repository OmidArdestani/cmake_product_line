#include "grpcapiserver.h"

#include <grpcpp/grpcpp.h>
#include <QMetaObject>
#include <QThread>
#include <stdexcept>
#include <unordered_set>

namespace {
class Registrar final : public pl::IServiceRegistrar
{
public:
    explicit Registrar(grpc::ServerBuilder& builder) : builder_(builder) {}
    void addService(grpc::Service& service) override
    {
        if (!services_.insert(&service).second)
            throw std::logic_error("Product registered the same gRPC service twice");
        builder_.RegisterService(&service);
    }
    bool empty() const { return services_.empty(); }
private:
    grpc::ServerBuilder& builder_;
    std::unordered_set<grpc::Service*> services_;
};
}

GrpcApiServer::GrpcApiServer(pl::IProduct& product, Config config)
    : product_(product), config_(std::move(config))
{
    if (config_.listenAddress.empty() || config_.shutdownGrace.count() < 0)
        throw std::invalid_argument("Invalid gRPC listening address or shutdown grace period");
}

GrpcApiServer::~GrpcApiServer()
{
    // Normal window close has already completed asynchronous shutdown. This
    // fallback also protects services during constructor failure/forced deletion.
    requestStop();
    if (worker_.joinable())
        worker_.join();
}

bool GrpcApiServer::isActive() const
{
    return state_ == State::Starting || state_ == State::Running || state_ == State::Stopping;
}

void GrpcApiServer::setState(State state)
{
    Q_ASSERT(QThread::currentThread() == thread());
    state_ = state;
    emit stateChanged();
}

void GrpcApiServer::start()
{
    Q_ASSERT(QThread::currentThread() == thread());
    if (isActive())
        return;
    if (worker_.joinable())
        worker_.join(); // only a completed worker can reach this state
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopRequested_ = false;
    }
    boundPort_ = 0;
    lastError_.clear();
    setState(State::Starting);
    try {
        worker_ = std::thread([this] { run(); });
    } catch (const std::exception& error) {
        lastError_ = QString::fromUtf8(error.what());
        setState(State::Failed);
    }
}

void GrpcApiServer::requestStop()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopRequested_ = true;
    }
    wake_.notify_one();
}

void GrpcApiServer::stop()
{
    Q_ASSERT(QThread::currentThread() == thread());
    if (!isActive() || state_ == State::Stopping)
        return;
    setState(State::Stopping);
    requestStop();
}

void GrpcApiServer::finish(QString error)
{
    QMetaObject::invokeMethod(this, [this, error = std::move(error)] {
        boundPort_ = 0;
        lastError_ = state_ == State::Stopping ? QString() : error;
        setState(lastError_.isEmpty() ? State::Stopped : State::Failed);
    }, Qt::QueuedConnection);
}

void GrpcApiServer::run()
{
    try {
        grpc::ServerBuilder builder;
        // Bind failure must be reported rather than silently sharing a port.
        builder.AddChannelArgument("grpc.so_reuseport", 0);
        int port = 0;
        builder.AddListeningPort(config_.listenAddress, grpc::InsecureServerCredentials(), &port);
        Registrar registrar(builder);
        product_.registerServices(registrar);
        if (registrar.empty())
            throw std::runtime_error("The selected product registered no gRPC services");
        auto server = builder.BuildAndStart();
        if (!server || port == 0)
            throw std::runtime_error("Could not listen on " + config_.listenAddress);
        QMetaObject::invokeMethod(this, [this, port] {
            if (state_ == State::Starting) {
                boundPort_ = port;
                setState(State::Running);
            }
        }, Qt::QueuedConnection);
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [this] { return stopRequested_; });
        }
        // Handlers never wait for the Qt thread. The deadline cancels remaining
        // calls, but handlers still must return cooperatively before Wait ends.
        server->Shutdown(std::chrono::system_clock::now() + config_.shutdownGrace);
        server->Wait();
        server.reset();
        finish();
    } catch (const std::exception& error) {
        finish(QString::fromUtf8(error.what()));
    } catch (...) {
        finish(QStringLiteral("Unknown failure in the gRPC server worker"));
    }
}
