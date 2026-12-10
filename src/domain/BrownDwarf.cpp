#include "BrownDwarf.h"

BrownDwarf::BrownDwarf(double mass, const VectorND& position, const VectorND& velocity)
    : CelestialBody(mass, position, velocity) {
}

Appearance BrownDwarf::appearance() const {
    Appearance result = CelestialBody::appearance();
    result.symbol = 'b';
    result.radius = 0.55;
    result.color = {170, 95, 65};
    result.glow = 0.5;
    return result;
}

const char* BrownDwarf::typeName() const {
    return "BrownDwarf";
}

std::unique_ptr<CelestialBody> BrownDwarf::clone() const {
    return std::make_unique<BrownDwarf>(*this);
}
