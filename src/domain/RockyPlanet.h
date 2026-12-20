#pragma once
#include "Planet.h"

class RockyPlanet : public Planet {
public:
    RockyPlanet(double m, const VectorND& p, const VectorND& v)
        : Planet(m, p, v, 0.25, BodyColor{100, 170, 240}) {
    }

    Appearance appearance() const override {
        Appearance res = Planet::appearance();
        res.sym = 'P';
        res.surface = SurfaceStyle::Rocky;
        return res;
    }
    const char* typeName() const override { return "RockyPlanet"; }
    std::unique_ptr<CelestialBody> clone() const override {
        return std::make_unique<RockyPlanet>(*this);
    }
};
