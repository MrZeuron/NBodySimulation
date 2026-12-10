#include "BlackHole.h"

BlackHole::BlackHole(double m, const VectorND& p, const VectorND& v)
    : StellarRemnant(m, p, v) {
}

Appearance BlackHole::appearance() const {
    Appearance res = StellarRemnant::appearance();
    res.sym = 'B';
    res.r = 0.3;
    res.col = {25, 20, 35};
    res.gl = 0.0;
    res.surface = SurfaceStyle::Dark;
    return res;
}

const char* BlackHole::typeName() const {
    return "BlackHole";
}

std::unique_ptr<CelestialBody> BlackHole::clone() const {
    return std::make_unique<BlackHole>(*this);
}
