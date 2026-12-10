#include "Meteoroid.h"

Meteoroid::Meteoroid(double mass, const VectorND& position, const VectorND& velocity)
    : SmallBody(mass, position, velocity) {
}

Appearance Meteoroid::appearance() const {
    Appearance result = SmallBody::appearance();
    result.symbol = 't';
    result.radius = 0.06;
    result.color = {135, 125, 120};
    return result;
}

const char* Meteoroid::typeName() const {
    return "Meteoroid";
}

std::unique_ptr<CelestialBody> Meteoroid::clone() const {
    return std::make_unique<Meteoroid>(*this);
}
