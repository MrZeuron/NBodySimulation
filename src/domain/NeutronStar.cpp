#include "NeutronStar.h"

NeutronStar::NeutronStar(double m, const VectorND& p, const VectorND& v)
    : StellarRemnant(m, p, v) {
}

Appearance NeutronStar::appearance() const {
    Appearance res = StellarRemnant::appearance();
    res.sym = 'N';
    res.r = 0.18;
    res.col = {155, 175, 255};
    res.gl = 0.9;
    return res;
}

const char* NeutronStar::typeName() const {
    return "NeutronStar";
}

std::unique_ptr<CelestialBody> NeutronStar::clone() const {
    return std::make_unique<NeutronStar>(*this);
}
