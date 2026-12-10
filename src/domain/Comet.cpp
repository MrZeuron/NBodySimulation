#include "Comet.h"

Comet::Comet(double m, const VectorND& p, const VectorND& v)
    : SmallBody(m, p, v) {
}

Appearance Comet::appearance() const {
    Appearance res = SmallBody::appearance();
    res.sym = 'c';
    res.r = 0.12;
    res.col = {180, 225, 245};
    res.gl = 0.5;
    return res;
}

const char* Comet::typeName() const {
    return "Comet";
}

std::unique_ptr<CelestialBody> Comet::clone() const {
    return std::make_unique<Comet>(*this);
}
