#include "StellarRemnant.h"

StellarRemnant::StellarRemnant(double mass, const VectorND& position, const VectorND& velocity)
    : CelestialBody(mass, position, velocity) {
}

Appearance StellarRemnant::appearance() const {
    Appearance result = CelestialBody::appearance();
    result.symbol = 'r';
    result.radius = 0.3;
    result.color = {190, 200, 220};
    result.glow = 0.25;
    return result;
}

const char* StellarRemnant::typeName() const {
    return "StellarRemnant";
}

std::unique_ptr<CelestialBody> StellarRemnant::clone() const {
    return std::make_unique<StellarRemnant>(*this);
}
