#pragma once
#include "SmallBody.h"

class Comet : public SmallBody {
public:
    using SmallBody::SmallBody;

    Appearance appearance() const override {
        return {'c', {180, 225, 245}, 0.12, 0.5, SurfaceStyle::Irregular};
    }
    const char* typeName() const override { return "Comet"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<Comet>(*this);
    }
};
