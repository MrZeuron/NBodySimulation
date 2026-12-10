#include "VectorND.h"

#include <cmath>
#include <stdexcept>

VectorND::VectorND(std::size_t d)
    : d1(d) {
    requireValidDimension(d);
    cs.fill(0.0);
}

VectorND::VectorND(std::size_t d, double val)
    : d1(d) {
    requireValidDimension(d);
    cs.fill(val);
}

VectorND VectorND::zero2() {
    return VectorND(2);
}

std::size_t VectorND::dimension() const {
    return d1;
}

double& VectorND::operator[](std::size_t ix) {
    if (ix >= d1) {
        throw std::out_of_range("Vector index is out of range");
    }
    return cs[ix];
}

double VectorND::operator[](std::size_t ix) const {
    if (ix >= d1) {
        throw std::out_of_range("Vector index is out of range");
    }
    return cs[ix];
}

VectorND VectorND::operator+(const VectorND& o) const {
    requireMatchingDimension(o);

    VectorND res(dimension());
    for (std::size_t i = 0; i < dimension(); ++i) {
        res[i] = cs[i] + o[i];
    }
    return res;
}

VectorND VectorND::operator-(const VectorND& o) const {
    requireMatchingDimension(o);

    VectorND res(dimension());
    for (std::size_t i = 0; i < dimension(); ++i) {
        res[i] = cs[i] - o[i];
    }
    return res;
}

VectorND VectorND::operator*(double sc) const {
    VectorND res(dimension());
    for (std::size_t i = 0; i < dimension(); ++i) {
        res[i] = cs[i] * sc;
    }
    return res;
}

VectorND& VectorND::operator+=(const VectorND& o) {
    requireMatchingDimension(o);

    for (std::size_t i = 0; i < dimension(); ++i) {
        cs[i] += o[i];
    }
    return *this;
}

VectorND& VectorND::operator-=(const VectorND& o) {
    requireMatchingDimension(o);

    for (std::size_t i = 0; i < dimension(); ++i) {
        cs[i] -= o[i];
    }
    return *this;
}

double VectorND::dot(const VectorND& o) const {
    requireMatchingDimension(o);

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

void VectorND::requireValidDimension(std::size_t d) const {
    if (d != 2) {
        throw std::invalid_argument("VectorND supports only 2 dimensions");
    }
}

void VectorND::requireMatchingDimension(const VectorND& o) const {
    if (dimension() != o.dimension()) {
        throw std::invalid_argument("Vector dimensions do not match");
    }
}
