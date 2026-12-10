#include "Meteoroid.h"

Meteoroid::Meteoroid(double m, const VectorND& p, const VectorND& v)
    : SmallBody(m, p, v) {
}

Appearance Meteoroid::appearance() const {
    Appearance res = SmallBody::appearance();
    res.sym = 't';
    res.r = 0.06;
    res.col = {135, 125, 120};
    return res;
}

const char* Meteoroid::typeName() const {
    return "Meteoroid";
}

std::unique_ptr<CelestialBody> Meteoroid::clone() const {
    return std::make_unique<Meteoroid>(*this);
}
