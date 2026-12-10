#include "YellowDwarf.h"

YellowDwarf::YellowDwarf(double mass, const VectorND& position, const VectorND& velocity)
    : Star(mass, position, velocity, 1.2, 1.0, 5800.0) {
}

Appearance YellowDwarf::appearance() const {
    Appearance result = Star::appearance();
    result.symbol = 'Y';
    return result;
}

const char* YellowDwarf::typeName() const {
    return "YellowDwarf";
}

std::unique_ptr<CelestialBody> YellowDwarf::clone() const {
    return std::make_unique<YellowDwarf>(*this);
}
