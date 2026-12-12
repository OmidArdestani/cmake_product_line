#pragma once

#include <QObject>
#include <QString>

#include <atomic>
#include <stdexcept>
#include <mutex>
#include <utility>

namespace pl {

class ModuleDisabled : public std::logic_error
{
public:
    ModuleDisabled() : std::logic_error("Cannot run a disabled module") {}
};

// State operations are thread-safe; widgets observe stateChanged with a queued
// connection and read current state, rather than relying on signal ordering.
class Module : public QObject
{
    Q_OBJECT
public:
    Module(QString id, QString name)
        : id_(std::move(id)), name_(std::move(name))
    {
    }

    virtual ~Module() = default;
    virtual QString id() const { return id_; }
    virtual QString name() const { return name_; }
    virtual bool isEnabled() const { return enabled_.load(); }
    virtual void setEnabled(bool enabled)
    {
        bool changed;
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            changed = enabled_.exchange(enabled) != enabled;
        }
        if (changed)
            emit stateChanged();
    }

    virtual void run()
    {
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            if (!enabled_.load())
                throw ModuleDisabled();
            ++runCount_;
        }
        emit stateChanged();
    }

    unsigned int runCount() const { return runCount_.load(); }

signals:
    void stateChanged();

private:
    const QString id_;
    const QString name_;
    std::mutex stateMutex_;
    std::atomic_bool enabled_{false};
    std::atomic_uint runCount_{0};
};

class CoreModule1 : public Module
{
public:
    CoreModule1() : Module(QStringLiteral("module1"), QStringLiteral("Core module 1")) {}
};

class CoreModule2 : public Module
{
public:
    CoreModule2() : Module(QStringLiteral("module2"), QStringLiteral("Core module 2")) {}
};

class CoreModule3 : public Module
{
public:
    CoreModule3() : Module(QStringLiteral("module3"), QStringLiteral("Core module 3")) {}
};

class CoreModule4 : public Module
{
public:
    CoreModule4() : Module(QStringLiteral("module4"), QStringLiteral("Core module 4")) {}
};

} // namespace pl
