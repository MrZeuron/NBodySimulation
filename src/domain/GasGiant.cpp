#include "GasGiant.h"

GasGiant::GasGiant(double m, const VectorND& p, const VectorND& v)
    : Planet(m, p, v, 0.55, BodyColor{210, 170, 110}) {
}

Appearance GasGiant::appearance() const {
    Appearance res = Planet::appearance();
    res.sym = 'G';
    res.surface = SurfaceStyle::Banded;
    return res;
}

const char* GasGiant::typeName() const {
    return "GasGiant";
}

std::unique_ptr<CelestialBody> GasGiant::clone() const {
    return std::make_unique<GasGiant>(*this);
}
