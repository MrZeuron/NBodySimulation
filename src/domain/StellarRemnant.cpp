#include "StellarRemnant.h"

StellarRemnant::StellarRemnant(double m, const VectorND& p, const VectorND& v)
    : CelestialBody(m, p, v) {
}

Appearance StellarRemnant::appearance() const {
    Appearance res = CelestialBody::appearance();
    res.sym = 'r';
    res.r = 0.3;
    res.col = {190, 200, 220};
    res.gl = 0.25;
    return res;
}

const char* StellarRemnant::typeName() const {
    return "StellarRemnant";
}

std::unique_ptr<CelestialBody> StellarRemnant::clone() const {
    return std::make_unique<StellarRemnant>(*this);
}
