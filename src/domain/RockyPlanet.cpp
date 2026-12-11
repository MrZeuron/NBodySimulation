#include "RockyPlanet.h"

RockyPlanet::RockyPlanet(double m, const VectorND& p, const VectorND& v)
    : Planet(m, p, v, 0.25, BodyColor{100, 170, 240}) {
}

Appearance RockyPlanet::appearance() const {
    Appearance res = Planet::appearance();
    res.sym = 'P';
    res.surface = SurfaceStyle::Rocky;
    return res;
}

const char* RockyPlanet::typeName() const {
    return "RockyPlanet";
}

std::unique_ptr<CelestialBody> RockyPlanet::clone() const {
    return std::make_unique<RockyPlanet>(*this);
}
