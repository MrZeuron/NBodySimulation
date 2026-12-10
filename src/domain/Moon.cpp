#include "Moon.h"

Moon::Moon(double m, const VectorND& p, const VectorND& v)
    : CelestialBody(m, p, v) {
}

Appearance Moon::appearance() const {
    Appearance res = CelestialBody::appearance();
    res.sym = 'm';
    res.surface = SurfaceStyle::Cratered;
    res.r = 0.15;
    res.col = {160, 160, 170};
    return res;
}

const char* Moon::typeName() const {
    return "Moon";
}

std::unique_ptr<CelestialBody> Moon::clone() const {
    return std::make_unique<Moon>(*this);
}
