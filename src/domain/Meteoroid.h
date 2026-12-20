#pragma once
#include "SmallBody.h"

class Meteoroid : public SmallBody {
public:
    using SmallBody::SmallBody;

    Appearance appearance() const override {
        return {'t', {135, 125, 120}, 0.06, 0.0, SurfaceStyle::Irregular};
    }
    const char* typeName() const override { return "Meteoroid"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<Meteoroid>(*this);
    }
};
