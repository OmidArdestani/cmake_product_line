#pragma once

#include <QMainWindow>
#include <pl_core/product.h>
#include "ProductLineAPI/grpcapiserver.h"
#include "Menus/MenuIds.h"
#include <memory>

namespace app { class ToolController; }
namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow, private pl::IApplication
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr,
                        GrpcApiServer::Config config = GrpcApiServer::Config{});
    ~MainWindow() override;
    GrpcApiServer& apiServer() { return *apiServer_; }

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void setMainContent(std::unique_ptr<QWidget> content) override;
    void addProductCommand(pl::MenuCommand command) override;
    void buildMenus();

    std::unique_ptr<Ui::MainWindow> ui;
    std::unique_ptr<pl::IProduct> product;
    std::unique_ptr<GrpcApiServer> apiServer_;
    std::unique_ptr<app::ApplicationMenuSystem> menus;
    std::unique_ptr<app::ToolController> tools;
    bool contentSet_ = false;
    bool contributionsOpen_ = false;
    bool closing_ = false;
};
