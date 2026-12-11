#include "IceGiant.h"

IceGiant::IceGiant(double m, const VectorND& p, const VectorND& v)
    : Planet(m, p, v, 0.45, BodyColor{125, 210, 230}) {
}

Appearance IceGiant::appearance() const {
    Appearance res = Planet::appearance();
    res.sym = 'I';
    res.surface = SurfaceStyle::Banded;
    return res;
}

const char* IceGiant::typeName() const {
    return "IceGiant";
}

std::unique_ptr<CelestialBody> IceGiant::clone() const {
    return std::make_unique<IceGiant>(*this);
}
