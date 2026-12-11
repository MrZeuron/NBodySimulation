#include "WhiteDwarf.h"

WhiteDwarf::WhiteDwarf(double m, const VectorND& p, const VectorND& v)
    : StellarRemnant(m, p, v) {
}

Appearance WhiteDwarf::appearance() const {
    Appearance res = StellarRemnant::appearance();
    res.sym = 'W';
    res.r = 0.25;
    res.col = {225, 240, 255};
    res.gl = 0.8;
    return res;
}

const char* WhiteDwarf::typeName() const {
    return "WhiteDwarf";
}

std::unique_ptr<CelestialBody> WhiteDwarf::clone() const {
    return std::make_unique<WhiteDwarf>(*this);
}
