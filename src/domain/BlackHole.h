#pragma once
#include "StellarRemnant.h"

class BlackHole : public StellarRemnant {
public:
    using StellarRemnant::StellarRemnant;

    Appearance appearance() const override {
        return {'B', {25, 20, 35}, 0.3, 0.0, SurfaceStyle::Dark};
    }
    const char* typeName() const override { return "BlackHole"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<BlackHole>(*this);
    }
};
