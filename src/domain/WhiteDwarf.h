#pragma once
#include "StellarRemnant.h"

class WhiteDwarf : public StellarRemnant {
public:
    using StellarRemnant::StellarRemnant;

    Appearance appearance() const override {
        return {'W', {225, 240, 255}, 0.25, 0.8};
    }
    const char* typeName() const override { return "WhiteDwarf"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<WhiteDwarf>(*this);
    }
};
