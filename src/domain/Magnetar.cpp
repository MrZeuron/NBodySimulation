#include "Magnetar.h"

Magnetar::Magnetar(double m, const VectorND& p, const VectorND& v)
    : NeutronStar(m, p, v) {
}

Appearance Magnetar::appearance() const {
    Appearance res = NeutronStar::appearance();
    res.sym = 'M';
    res.col = {225, 145, 245};
    res.gl = 1.5;
    return res;
}

const char* Magnetar::typeName() const {
    return "Magnetar";
}

std::unique_ptr<CelestialBody> Magnetar::clone() const {
    return std::make_unique<Magnetar>(*this);
}
