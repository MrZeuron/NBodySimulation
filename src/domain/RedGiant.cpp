#include "RedGiant.h"

RedGiant::RedGiant(double m, const VectorND& p, const VectorND& v)
    : Star(m, p, v, 2.1, 4.0, 3500.0) {
}

Appearance RedGiant::appearance() const {
    Appearance res = Star::appearance();
    res.sym = 'R';
    return res;
}

const char* RedGiant::typeName() const {
    return "RedGiant";
}

std::unique_ptr<CelestialBody> RedGiant::clone() const {
    return std::make_unique<RedGiant>(*this);
}
