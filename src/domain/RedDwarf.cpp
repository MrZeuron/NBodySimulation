#include "RedDwarf.h"

RedDwarf::RedDwarf(double mass, const VectorND& position, const VectorND& velocity)
    : Star(mass, position, velocity, 0.5, 0.3, 3200.0) {
}

Appearance RedDwarf::appearance() const {
    Appearance result = Star::appearance();
    result.symbol = 'd';
    return result;
}

const char* RedDwarf::typeName() const {
    return "RedDwarf";
}

std::unique_ptr<CelestialBody> RedDwarf::clone() const {
    return std::make_unique<RedDwarf>(*this);
}
