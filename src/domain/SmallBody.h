#pragma once
#include "CelestialBody.h"

class SmallBody : public CelestialBody {
public:
    using CelestialBody::CelestialBody;

    Appearance appearance() const override {
        return {'s', {145, 145, 155}, 0.1, 0.0, SurfaceStyle::Irregular};
    }
    const char* typeName() const override { return "SmallBody"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<SmallBody>(*this);
    }
};
