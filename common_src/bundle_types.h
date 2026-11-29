#ifndef BUNDLE_TYPES_H
#define BUNDLE_TYPES_H

#include <cstdint>

enum class BundleType : uint8_t {
    CROPS,
    METALS,
    ANIMALS,
    FIGHT,
    MONEY
};

#endif