#pragma once
#include <pl_core/module.h>

namespace product4 {
// Product-specific naming is deliberately kept out of Core. Further behavior
// can override a module operation, preserving Core's thread-safety contract.
template<class CoreModuleType>
class ProductModule final : public CoreModuleType
{
public:
    QString name() const override
    {
        return QStringLiteral("Product_4 ") + CoreModuleType::name();
    }
};
}
