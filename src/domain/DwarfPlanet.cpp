#include "DwarfPlanet.h"

DwarfPlanet::DwarfPlanet(double mass, const VectorND& position, const VectorND& velocity)
    : CelestialBody(mass, position, velocity) {
}

Appearance DwarfPlanet::appearance() const {
    Appearance result = CelestialBody::appearance();
    result.symbol = 'D';
    result.radius = 0.18;
    result.color = {160, 180, 200};
    result.surface = SurfaceStyle::Cratered;
    return result;
}

const char* DwarfPlanet::typeName() const {
    return "DwarfPlanet";
}

std::unique_ptr<CelestialBody> DwarfPlanet::clone() const {
    return std::make_unique<DwarfPlanet>(*this);
}
