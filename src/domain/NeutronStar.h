#pragma once
#include "StellarRemnant.h"

class NeutronStar : public StellarRemnant {
public:
    using StellarRemnant::StellarRemnant;

    Appearance appearance() const override {
        return {'N', {155, 175, 255}, 0.18, 0.9};
    }
    const char* typeName() const override { return "NeutronStar"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<NeutronStar>(*this);
    }
};
