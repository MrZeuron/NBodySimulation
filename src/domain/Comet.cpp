#include "Comet.h"

Comet::Comet(double mass, const VectorND& position, const VectorND& velocity)
    : SmallBody(mass, position, velocity) {
}

Appearance Comet::appearance() const {
    Appearance result = SmallBody::appearance();
    result.symbol = 'c';
    result.radius = 0.12;
    result.color = {180, 225, 245};
    result.glow = 0.5;
    return result;
}

const char* Comet::typeName() const {
    return "Comet";
}

std::unique_ptr<CelestialBody> Comet::clone() const {
    return std::make_unique<Comet>(*this);
}
