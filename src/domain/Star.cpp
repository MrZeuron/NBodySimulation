#include "Star.h"
#include <cmath>
#include <stdexcept>

Star::Star(double m, const VectorND& p, const VectorND& v,
           double r, double luminosity, double temperature)
    : CelestialBody(m, p, v), radius_(r),
      luminosity_(luminosity), temperature_(temperature) {
    if (!std::isfinite(r) || r <= 0.0 || !std::isfinite(luminosity)
        || luminosity < 0.0 || !std::isfinite(temperature) || temperature <= 0.0) {
        throw std::invalid_argument("Invalid star appearance parameters");
    }
}
double Star::luminosity() const {
    return luminosity_;
}

double Star::temperature() const {
    return temperature_;
}

Appearance Star::appearance() const {
    Appearance res;
    res.sym = 'S';
    res.r = radius_;
    res.gl = std::log1p(luminosity_);
    res.col = {255, 230, 160};
    if (temperature_ < 4500.0) {
        res.col = {255, 100, 50};
    } else if (temperature_ > 7500.0) {
        res.col = {170, 210, 255};
    }
    return res;
}
const char* Star::typeName() const {
    return "Star";
}

std::unique_ptr<CelestialBody> Star::clone() const {
    return std::make_unique<Star>(*this);
}
