#include "IceGiant.h"

IceGiant::IceGiant(double mass, const VectorND& position, const VectorND& velocity)
    : Planet(mass, position, velocity, 0.45, BodyColor{125, 210, 230}) {
}

Appearance IceGiant::appearance() const {
    Appearance result = Planet::appearance();
    result.symbol = 'I';
    result.surface = SurfaceStyle::Banded;
    return result;
}

const char* IceGiant::typeName() const {
    return "IceGiant";
}

std::unique_ptr<CelestialBody> IceGiant::clone() const {
    return std::make_unique<IceGiant>(*this);
}
