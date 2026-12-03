#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Menus/ApplicationMenus.h"
#include "Menus/ApplicationIcons.h"
#include "Tools/ToolController.h"
#include <pl_core/product_factory.h>
#include <QCloseEvent>
#include <QDebug>
#include <QEvent>
#include <QStatusBar>
#include <QTimer>
#include <QThread>
#include <stdexcept>

MainWindow::MainWindow(QWidget* parent, GrpcApiServer::Config config)
    : QMainWindow(parent), ui(std::make_unique<Ui::MainWindow>()), product(pl::createProduct())
{
    // Explicitly pull the resource object from the static host library.
    Q_INIT_RESOURCE(icons);
    if (!product)
        throw std::runtime_error("The selected product factory returned null");
    apiServer_ = std::make_unique<GrpcApiServer>(*product, std::move(config));
    ui->setupUi(this);
    setWindowTitle(product->name());
    buildMenus();
    connect(apiServer_.get(), &GrpcApiServer::stateChanged, this, [this] {
        if (closing_ && !apiServer_->isActive())
            QTimer::singleShot(0, this, &QWidget::close);
    });
    apiServer_->start();
}

MainWindow::~MainWindow()
{
    // Order is intentional, including when the window is deleted without close:
    // workers/services, command callbacks and views, then product logic.
    apiServer_.reset();
    tools.reset();
    menus.reset();
    delete takeCentralWidget();
    product.reset();
}

void MainWindow::setMainContent(std::unique_ptr<QWidget> content)
{
    Q_ASSERT(QThread::currentThread() == thread());
    if (!contributionsOpen_ || contentSet_ || !content || content->parent())
        throw std::logic_error("Contribute exactly one unparented content widget during attachment");
    delete takeCentralWidget();
    setCentralWidget(content.release());
    contentSet_ = true;
}

void MainWindow::addProductCommand(pl::MenuCommand command)
{
    Q_ASSERT(QThread::currentThread() == thread());
    if (!contributionsOpen_)
        throw std::logic_error("Product commands must be contributed during attachment");
    tools->addProductCommand(std::move(command));
}

void MainWindow::buildMenus()
{
    menus = std::make_unique<app::ApplicationMenuSystem>(*this);
    tools = std::make_unique<app::ToolController>(*menus, *apiServer_,
        [this](const QString& message, bool error) {
            statusBar()->showMessage(message, error ? 15000 : 5000);
            if (error)
                qWarning().noquote() << message;
            else
                qInfo().noquote() << message;
        });
    for (auto* module : product->modules())
        tools->addModule(*module);
    contributionsOpen_ = true;
    product->contributeUi(*this);
    contributionsOpen_ = false;
    if (!contentSet_)
        throw std::runtime_error("The selected product did not contribute main content");
    if (!app::registerApplicationIcons(*menus)
        || !menus->build(app::applicationMenus(*this, *menus, *tools)))
        throw std::runtime_error("Application menu registration failed");
    tools->syncApi();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (apiServer_->isActive()) {
        event->ignore();
        closing_ = true;
        setEnabled(false);
        apiServer_->stop();
        return;
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange && menus && tools) {
        ui->retranslateUi(this);
        setWindowTitle(product->name());
        menus->retranslate();
        tools->syncApi();
    }
}
