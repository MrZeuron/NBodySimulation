#include "Magnetar.h"

Magnetar::Magnetar(double mass, const VectorND& position, const VectorND& velocity)
    : NeutronStar(mass, position, velocity) {
}

Appearance Magnetar::appearance() const {
    Appearance result = NeutronStar::appearance();
    result.symbol = 'M';
    result.color = {225, 145, 245};
    result.glow = 1.5;
    return result;
}

const char* Magnetar::typeName() const {
    return "Magnetar";
}

std::unique_ptr<CelestialBody> Magnetar::clone() const {
    return std::make_unique<Magnetar>(*this);
}
