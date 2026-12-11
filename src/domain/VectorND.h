#pragma once

#include <array>
#include <cstddef>

// Вектор из двух координат.
class VectorND {
public:
    explicit VectorND(std::size_t d);
    VectorND(std::size_t d, double val);

    static VectorND zero2();

    std::size_t dimension() const;
    double& operator[](std::size_t ix);
    double operator[](std::size_t ix) const;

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
    std::size_t d1;

    void requireValidDimension(std::size_t d) const;
    void requireMatchingDimension(const VectorND& o) const;
};
