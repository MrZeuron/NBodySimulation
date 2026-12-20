#pragma once
#include "CelestialBody.h"

class Moon : public CelestialBody {
public:
    using CelestialBody::CelestialBody;

    Appearance appearance() const override {
        return {'m', {160, 160, 170}, 0.15, 0.0, SurfaceStyle::Cratered};
    }
    const char* typeName() const override { return "Moon"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<Moon>(*this);
    }
};
