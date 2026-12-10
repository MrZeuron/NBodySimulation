#include "Supergiant.h"

Supergiant::Supergiant(double mass, const VectorND& position, const VectorND& velocity)
    : Star(mass, position, velocity, 3.0, 8.0, 4700.0) {
}

Appearance Supergiant::appearance() const {
    Appearance result = Star::appearance();
    result.symbol = 'U';
    return result;
}

const char* Supergiant::typeName() const {
    return "Supergiant";
}

std::unique_ptr<CelestialBody> Supergiant::clone() const {
    return std::make_unique<Supergiant>(*this);
}
