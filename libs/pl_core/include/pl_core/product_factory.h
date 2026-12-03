#pragma once

#include "product.h"
#include <memory>

namespace pl {
// Exactly one selected product library defines this symbol. No registration,
// global constructors, generated protobuf headers, or linker tricks required.
std::unique_ptr<IProduct> createProduct();
}
