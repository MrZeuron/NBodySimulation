#include "VectorND.h"

#include <cmath>
#include <stdexcept>

VectorND::VectorND(std::size_t d)
    : VectorND(d, 0.0) {}

VectorND::VectorND(std::size_t d, double val) {
    if (d != 2) throw std::invalid_argument("VectorND supports only 2 dimensions");
    cs.fill(val);
}

VectorND VectorND::operator+(const VectorND& o) const {
    VectorND res = *this;
    return res += o;
}

VectorND VectorND::operator-(const VectorND& o) const {
    VectorND res = *this;
    return res -= o;
}

VectorND VectorND::operator*(double sc) const {
    VectorND res(dimension());
    for (std::size_t i = 0; i < dimension(); ++i) {
        res[i] = cs[i] * sc;
    }
    return res;
}

VectorND& VectorND::operator+=(const VectorND& o) {
    for (std::size_t i = 0; i < dimension(); ++i) {
        cs[i] += o[i];
    }
    return *this;
}

VectorND& VectorND::operator-=(const VectorND& o) {
    for (std::size_t i = 0; i < dimension(); ++i) {
        cs[i] -= o[i];
    }
    return *this;
}

double VectorND::dot(const VectorND& o) const {
    double res = 0.0;
    for (std::size_t i = 0; i < dimension(); ++i) {
        res += cs[i] * o[i];
    }
    return res;
}

double VectorND::squaredNorm() const {
    return dot(*this);
}

double VectorND::norm() const {
    return std::sqrt(squaredNorm());
}
