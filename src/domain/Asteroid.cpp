#include "Asteroid.h"

Asteroid::Asteroid(double m, const VectorND& p, const VectorND& v)
    : SmallBody(m, p, v) {
}

Appearance Asteroid::appearance() const {
    Appearance res = SmallBody::appearance();
    res.sym = 'a';
    res.surface = SurfaceStyle::Irregular;
    res.r = 0.1;
    res.col = {150, 120, 95};
    return res;
}

const char* Asteroid::typeName() const {
    return "Asteroid";
}

std::unique_ptr<CelestialBody> Asteroid::clone() const {
    return std::make_unique<Asteroid>(*this);
}
