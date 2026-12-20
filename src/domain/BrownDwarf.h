#pragma once
#include "CelestialBody.h"

class BrownDwarf : public CelestialBody {
public:
    using CelestialBody::CelestialBody;

    Appearance appearance() const override {
        return {'b', {170, 95, 65}, 0.55, 0.5};
    }
    const char* typeName() const override { return "BrownDwarf"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<BrownDwarf>(*this);
    }
};
