#pragma once

#include <array>
#include <cstddef>

// Вектор из двух координат.
class VectorND {
public:
    explicit VectorND(std::size_t d);
    VectorND(std::size_t d, double val);

    static VectorND zero2() { return VectorND(2); }

    std::size_t dimension() const { return cs.size(); }
    double& operator[](std::size_t ix) { return cs.at(ix); }
    double operator[](std::size_t ix) const { return cs.at(ix); }

    VectorND operator+(const VectorND& o) const;
    VectorND operator-(const VectorND& o) const;
    VectorND operator*(double sc) const;
    VectorND& operator+=(const VectorND& o);
    VectorND& operator-=(const VectorND& o);

    double dot(const VectorND& o) const;
    double squaredNorm() const;
    double norm() const;

private:
    std::array<double, 2> cs;
};
