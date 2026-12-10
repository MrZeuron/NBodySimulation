#include "BlackHole.h"

BlackHole::BlackHole(double mass, const VectorND& position, const VectorND& velocity)
    : StellarRemnant(mass, position, velocity) {
}

Appearance BlackHole::appearance() const {
    Appearance result = StellarRemnant::appearance();
    result.symbol = 'B';
    result.radius = 0.3;
    result.color = {25, 20, 35};
    result.glow = 0.0;
    result.surface = SurfaceStyle::Dark;
    return result;
}

const char* BlackHole::typeName() const {
    return "BlackHole";
}

std::unique_ptr<CelestialBody> BlackHole::clone() const {
    return std::make_unique<BlackHole>(*this);
}
