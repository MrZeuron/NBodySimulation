#pragma once
#include "CelestialBody.h"

class DwarfPlanet : public CelestialBody {
public:
    using CelestialBody::CelestialBody;

    Appearance appearance() const override {
        return {'D', {160, 180, 200}, 0.18, 0.0, SurfaceStyle::Cratered};
    }
    const char* typeName() const override { return "DwarfPlanet"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<DwarfPlanet>(*this);
    }
};
