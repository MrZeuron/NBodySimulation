#pragma once
#include "CelestialBody.h"

class StellarRemnant : public CelestialBody {
public:
    using CelestialBody::CelestialBody;

    Appearance appearance() const override {
        return {'r', {190, 200, 220}, 0.3, 0.25};
    }
    const char* typeName() const override { return "StellarRemnant"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<StellarRemnant>(*this);
    }
};
