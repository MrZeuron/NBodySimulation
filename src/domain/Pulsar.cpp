#include "Pulsar.h"

Pulsar::Pulsar(double m, const VectorND& p, const VectorND& v)
    : NeutronStar(m, p, v) {
}

Appearance Pulsar::appearance() const {
    Appearance res = NeutronStar::appearance();
    res.sym = 'p';
    res.col = {120, 210, 255};
    res.gl = 1.3;
    return res;
}

const char* Pulsar::typeName() const {
    return "Pulsar";
}

std::unique_ptr<CelestialBody> Pulsar::clone() const {
    return std::make_unique<Pulsar>(*this);
}
