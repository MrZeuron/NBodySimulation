#include "YellowDwarf.h"

YellowDwarf::YellowDwarf(double m, const VectorND& p, const VectorND& v)
    : Star(m, p, v, 1.2, 1.0, 5800.0) {
}

Appearance YellowDwarf::appearance() const {
    Appearance res = Star::appearance();
    res.sym = 'Y';
    return res;
}

const char* YellowDwarf::typeName() const {
    return "YellowDwarf";
}

std::unique_ptr<CelestialBody> YellowDwarf::clone() const {
    return std::make_unique<YellowDwarf>(*this);
}
