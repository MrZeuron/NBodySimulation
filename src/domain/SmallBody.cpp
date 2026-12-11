#include "SmallBody.h"

SmallBody::SmallBody(double m, const VectorND& p, const VectorND& v)
    : CelestialBody(m, p, v) {
}

Appearance SmallBody::appearance() const {
    Appearance res = CelestialBody::appearance();
    res.sym = 's';
    res.r = 0.1;
    res.col = {145, 145, 155};
    res.surface = SurfaceStyle::Irregular;
    return res;
}

const char* SmallBody::typeName() const {
    return "SmallBody";
}

std::unique_ptr<CelestialBody> SmallBody::clone() const {
    return std::make_unique<SmallBody>(*this);
}
