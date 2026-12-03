#include "mainwindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QTimer>
#include <exception>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("BoardApplication"));
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Selected product desktop host"));
    parser.addHelpOption();
    parser.addOption({"api-address", "gRPC listening address (host:port; port 0 chooses a free port).",
                      "address", "127.0.0.1:50051"});
    parser.addOption({"smoke-test", "Start the selected product and API, then close cleanly."});
    parser.process(application);
    try {
        GrpcApiServer::Config config;
        config.listenAddress = parser.value("api-address").toStdString();
        MainWindow window(nullptr, config);
        int result = 0;
        if (parser.isSet("smoke-test")) {
            const auto finishSmoke = [&] {
                if (window.apiServer().state() == GrpcApiServer::State::Failed) {
                    result = 1;
                    window.close();
                } else if (window.apiServer().isRunning()) {
                    window.close();
                }
            };
            QObject::connect(&window.apiServer(), &GrpcApiServer::stateChanged, &window, finishSmoke);
            QTimer::singleShot(0, &window, finishSmoke);
            QTimer::singleShot(15000, &window, [&] { result = 1; window.close(); });
        }
        window.show();
        const int eventResult = application.exec();
        return result ? result : eventResult;
    } catch (const std::exception& error) {
        qCritical() << "Application startup failed:" << error.what();
        return 1;
    }
}
