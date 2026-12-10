#include "Supergiant.h"

Supergiant::Supergiant(double m, const VectorND& p, const VectorND& v)
    : Star(m, p, v, 3.0, 8.0, 4700.0) {
}

Appearance Supergiant::appearance() const {
    Appearance res = Star::appearance();
    res.sym = 'U';
    return res;
}

const char* Supergiant::typeName() const {
    return "Supergiant";
}

std::unique_ptr<CelestialBody> Supergiant::clone() const {
    return std::make_unique<Supergiant>(*this);
}
