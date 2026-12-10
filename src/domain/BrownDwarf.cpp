#include "BrownDwarf.h"

BrownDwarf::BrownDwarf(double m, const VectorND& p, const VectorND& v)
    : CelestialBody(m, p, v) {
}

Appearance BrownDwarf::appearance() const {
    Appearance res = CelestialBody::appearance();
    res.sym = 'b';
    res.r = 0.55;
    res.col = {170, 95, 65};
    res.gl = 0.5;
    return res;
}

const char* BrownDwarf::typeName() const {
    return "BrownDwarf";
}

std::unique_ptr<CelestialBody> BrownDwarf::clone() const {
    return std::make_unique<BrownDwarf>(*this);
}
