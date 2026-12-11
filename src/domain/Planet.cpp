#include "Planet.h"
#include <cmath>
#include <stdexcept>

Planet::Planet(double m, const VectorND& p, const VectorND& v,
               double r, BodyColor col)
    : CelestialBody(m, p, v), radius_(r), color_(col) {
    if (!std::isfinite(r) || r <= 0.0
        || col.cr < 0 || col.cr > 255 || col.cg < 0 || col.cg > 255
        || col.cb < 0 || col.cb > 255) {
        throw std::invalid_argument("Invalid planet appearance parameters");
    }
}
Appearance Planet::appearance() const {
    Appearance res;
    res.sym = 'P';
    res.r = radius_;
    res.col = color_;
    return res;
}
const char* Planet::typeName() const {
    return "Planet";
}

std::unique_ptr<CelestialBody> Planet::clone() const {
    return std::make_unique<Planet>(*this);
}
