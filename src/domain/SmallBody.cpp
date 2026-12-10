#include "SmallBody.h"

SmallBody::SmallBody(double mass, const VectorND& position, const VectorND& velocity)
    : CelestialBody(mass, position, velocity) {
}

Appearance SmallBody::appearance() const {
    Appearance result = CelestialBody::appearance();
    result.symbol = 's';
    result.radius = 0.1;
    result.color = {145, 145, 155};
    result.surface = SurfaceStyle::Irregular;
    return result;
}

const char* SmallBody::typeName() const {
    return "SmallBody";
}

std::unique_ptr<CelestialBody> SmallBody::clone() const {
    return std::make_unique<SmallBody>(*this);
}
