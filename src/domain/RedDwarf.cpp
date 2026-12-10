#include "RedDwarf.h"

RedDwarf::RedDwarf(double m, const VectorND& p, const VectorND& v)
    : Star(m, p, v, 0.5, 0.3, 3200.0) {
}

Appearance RedDwarf::appearance() const {
    Appearance res = Star::appearance();
    res.sym = 'd';
    return res;
}

const char* RedDwarf::typeName() const {
    return "RedDwarf";
}

std::unique_ptr<CelestialBody> RedDwarf::clone() const {
    return std::make_unique<RedDwarf>(*this);
}
