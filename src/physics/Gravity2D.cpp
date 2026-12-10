#include "Gravity2D.h"

Gravity2D::Gravity2D(double gravitationalConstant)
    : GravityModel(gravitationalConstant) {
}

std::size_t Gravity2D::dimension() const {
    return 2;
}
