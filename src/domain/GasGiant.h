#pragma once
#include "Planet.h"

class GasGiant : public Planet {
public:
    GasGiant(double m, const VectorND& p, const VectorND& v)
        : Planet(m, p, v, 0.55, BodyColor{210, 170, 110}) {
    }

    Appearance appearance() const override {
        Appearance res = Planet::appearance();
        res.sym = 'G';
        res.surface = SurfaceStyle::Banded;
        return res;
    }
    const char* typeName() const override { return "GasGiant"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<GasGiant>(*this);
    }
};
