#include <pl_core/product_factory.h>
#include <gtest/gtest.h>
#include <QApplication>
#include <QLabel>
#include <QPointer>
#include <QStringList>
#include <thread>

namespace {
class Application final : public pl::IApplication
{
public:
    void setMainContent(std::unique_ptr<QWidget> value) override { content = std::move(value); }
    void addProductCommand(pl::MenuCommand command) override { commands.push_back(std::move(command)); }
    std::unique_ptr<QWidget> content;
    std::vector<pl::MenuCommand> commands;
};

TEST(Product, OwnsItsOriginalModuleCombinationAndCustomNames)
{
    auto product = pl::createProduct();
    EXPECT_EQ(product->id(), QStringLiteral("Product_5"));
    QStringList ids;
    for (auto* module : product->modules()) {
        ids.append(module->id());
        EXPECT_TRUE(module->name().startsWith(QStringLiteral("Product_5 Core module ")));
        EXPECT_FALSE(module->isEnabled());
        EXPECT_THROW(module->run(), pl::ModuleDisabled);
        module->setEnabled(true);
        module->run();
        EXPECT_EQ(module->runCount(), 1u);
    }
    EXPECT_EQ(ids, (QStringList{QStringLiteral("module1"), QStringLiteral("module3"), QStringLiteral("module4")}));
}

TEST(Product, ContributesOwnedContentAndFunctionalCommand)
{
    auto product = pl::createProduct();
    Application application;
    product->contributeUi(application);
    ASSERT_NE(application.content, nullptr);
    EXPECT_EQ(application.content->parent(), nullptr);
    ASSERT_EQ(application.commands.size(), 1u);
    EXPECT_EQ(application.commands[0].id, QStringLiteral("product-info"));
    EXPECT_EQ(application.commands[0].label, QStringLiteral("About Product 5"));
    auto* heading = application.content->findChild<QLabel*>("productHeading");
    ASSERT_NE(heading, nullptr);
    EXPECT_EQ(heading->text(), product->name());
    application.commands[0].execute();
    EXPECT_TRUE(heading->text().contains("module controls"));
}

TEST(Product, WorkerNotificationsUpdateViewOnlyWhenUiProcessesEvents)
{
    auto product = pl::createProduct();
    Application application;
    product->contributeUi(application);
    auto* module = product->modules().first();
    auto* status = application.content->findChild<QLabel*>(module->id() + "Status");
    ASSERT_NE(status, nullptr);
    const auto before = status->text();
    std::thread worker([module] { module->setEnabled(true); module->run(); });
    worker.join();
    EXPECT_EQ(status->text(), before);
    QCoreApplication::processEvents();
    EXPECT_TRUE(status->text().contains("enabled; runs: 1"));
    // Queued deliveries and command callbacks are safe after view destruction.
    std::thread another([module] { module->setEnabled(false); });
    another.join();
    QPointer<QWidget> weak = application.content.get();
    application.content.reset();
    EXPECT_TRUE(weak.isNull());
    QCoreApplication::processEvents();
    EXPECT_NO_THROW(application.commands[0].execute());
}
} // namespace
