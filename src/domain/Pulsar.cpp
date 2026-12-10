#include "Pulsar.h"

Pulsar::Pulsar(double mass, const VectorND& position, const VectorND& velocity)
    : NeutronStar(mass, position, velocity) {
}

Appearance Pulsar::appearance() const {
    Appearance result = NeutronStar::appearance();
    result.symbol = 'p';
    result.color = {120, 210, 255};
    result.glow = 1.3;
    return result;
}

const char* Pulsar::typeName() const {
    return "Pulsar";
}

std::unique_ptr<CelestialBody> Pulsar::clone() const {
    return std::make_unique<Pulsar>(*this);
}
