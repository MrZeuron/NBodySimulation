#include "NeutronStar.h"

NeutronStar::NeutronStar(double mass, const VectorND& position, const VectorND& velocity)
    : StellarRemnant(mass, position, velocity) {
}

Appearance NeutronStar::appearance() const {
    Appearance result = StellarRemnant::appearance();
    result.symbol = 'N';
    result.radius = 0.18;
    result.color = {155, 175, 255};
    result.glow = 0.9;
    return result;
}

const char* NeutronStar::typeName() const {
    return "NeutronStar";
}

std::unique_ptr<CelestialBody> NeutronStar::clone() const {
    return std::make_unique<NeutronStar>(*this);
}
