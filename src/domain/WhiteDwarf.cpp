#include "WhiteDwarf.h"

WhiteDwarf::WhiteDwarf(double mass, const VectorND& position, const VectorND& velocity)
    : StellarRemnant(mass, position, velocity) {
}

Appearance WhiteDwarf::appearance() const {
    Appearance result = StellarRemnant::appearance();
    result.symbol = 'W';
    result.radius = 0.25;
    result.color = {225, 240, 255};
    result.glow = 0.8;
    return result;
}

const char* WhiteDwarf::typeName() const {
    return "WhiteDwarf";
}

std::unique_ptr<CelestialBody> WhiteDwarf::clone() const {
    return std::make_unique<WhiteDwarf>(*this);
}
