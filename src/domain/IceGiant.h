#pragma once
#include "Planet.h"

class IceGiant : public Planet {
public:
    IceGiant(double m, const VectorND& p, const VectorND& v)
        : Planet(m, p, v, 0.45, BodyColor{125, 210, 230}) {
    }

    Appearance appearance() const override {
        Appearance res = Planet::appearance();
        res.sym = 'I';
        res.surface = SurfaceStyle::Banded;
        return res;
    }
    const char* typeName() const override { return "IceGiant"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<IceGiant>(*this);
    }
};
