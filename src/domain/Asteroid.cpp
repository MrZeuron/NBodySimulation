#include "Asteroid.h"

Asteroid::Asteroid(double mass, const VectorND& position, const VectorND& velocity)
    : SmallBody(mass, position, velocity) {
}

Appearance Asteroid::appearance() const {
    Appearance result = SmallBody::appearance();
    result.symbol = 'a';
    result.surface = SurfaceStyle::Irregular;
    result.radius = 0.1;
    result.color = {150, 120, 95};
    return result;
}

const char* Asteroid::typeName() const {
    return "Asteroid";
}

std::unique_ptr<CelestialBody> Asteroid::clone() const {
    return std::make_unique<Asteroid>(*this);
}
