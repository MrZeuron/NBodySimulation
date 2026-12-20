#pragma once
#include "SmallBody.h"

class Asteroid : public SmallBody {
public:
    using SmallBody::SmallBody;

    Appearance appearance() const override {
        return {'a', {150, 120, 95}, 0.1, 0.0, SurfaceStyle::Irregular};
    }
    const char* typeName() const override { return "Asteroid"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<Asteroid>(*this);
    }
};
