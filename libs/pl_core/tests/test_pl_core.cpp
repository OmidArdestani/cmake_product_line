#include <pl_core/module.h>

#include <gtest/gtest.h>
#include <thread>

TEST(CoreModule, MustBeEnabledBeforeExecution)
{
    pl::CoreModule1 module;
    EXPECT_EQ(module.id(), QStringLiteral("module1"));
    EXPECT_FALSE(module.isEnabled());
    EXPECT_THROW(module.run(), std::logic_error);

    module.setEnabled(true);
    EXPECT_NO_THROW(module.run());
    EXPECT_EQ(module.runCount(), 1u);

    module.setEnabled(false);
    EXPECT_THROW(module.run(), std::logic_error);
}

TEST(CoreModule, MultipleWorkersSafelyAccumulateRuns)
{
    pl::CoreModule2 module;
    module.setEnabled(true);
    std::thread first([&] { for (int n = 0; n < 1000; ++n) module.run(); });
    std::thread second([&] { for (int n = 0; n < 1000; ++n) module.run(); });
    first.join();
    second.join();
    EXPECT_EQ(module.runCount(), 2000u);
}
