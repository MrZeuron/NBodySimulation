#include "DwarfPlanet.h"

DwarfPlanet::DwarfPlanet(double m, const VectorND& p, const VectorND& v)
    : CelestialBody(m, p, v) {
}

Appearance DwarfPlanet::appearance() const {
    Appearance res = CelestialBody::appearance();
    res.sym = 'D';
    res.r = 0.18;
    res.col = {160, 180, 200};
    res.surface = SurfaceStyle::Cratered;
    return res;
}

const char* DwarfPlanet::typeName() const {
    return "DwarfPlanet";
}

std::unique_ptr<CelestialBody> DwarfPlanet::clone() const {
    return std::make_unique<DwarfPlanet>(*this);
}
