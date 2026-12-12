#pragma once

#include <pl_core/product.h>
#include <QObject>
#include <QString>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

// Public operations and accessors run on the Qt UI thread. Product services
// must outlive this owner. Build, shutdown, and Wait all run on its worker.
class GrpcApiServer final : public QObject
{
    Q_OBJECT
public:
    struct Config {
        std::string listenAddress = "127.0.0.1:50051";
        std::chrono::milliseconds shutdownGrace{2000};
    };
    enum class State { Stopped, Starting, Running, Stopping, Failed };

    GrpcApiServer(pl::IProduct& product, Config config);
    ~GrpcApiServer() override;
    void start();
    void stop();
    State state() const { return state_; }
    bool isRunning() const { return state_ == State::Running; }
    bool isActive() const;
    int boundPort() const { return boundPort_; }
    QString lastError() const { return lastError_; }

signals:
    void stateChanged();

private:
    void run();
    void requestStop();
    void finish(QString error = {});
    void setState(State state);

    pl::IProduct& product_;
    const Config config_;
    State state_ = State::Stopped;
    int boundPort_ = 0;
    QString lastError_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stopRequested_ = false;
    std::thread worker_;
};
