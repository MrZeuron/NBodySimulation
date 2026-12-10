#include "VectorND.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {

// Универсальная проверка: при false тест сразу завершается с объяснением.
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

// Проверяет отклонение недопустимых размерностей конструктором.
void requireThrowsInvalidDimension(std::size_t d) {
    bool threw = false;
    try {
        VectorND vector(d);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "invalid dimensions must be rejected");
}

} // namespace

// Последовательность проверяет основные операции и ошибки.
int main() {
    VectorND a = VectorND::zero2();
    a[0] = 1.0;
    a[1] = 2.0;
    require(a.dimension() == 2, "2D vector must contain two components");
    require(std::abs(a.norm() - std::sqrt(5.0)) < 1e-12, "norm calculation is incorrect");
    require(std::abs(a.squaredNorm() - 5.0) < 1e-12, "squared norm calculation is incorrect");

    VectorND b(2, 2.0);
    VectorND sum = a + b;
    require(std::abs(sum[0] - 3.0) < 1e-12, "addition is incorrect");
    require(std::abs(a.dot(b) - 6.0) < 1e-12, "dot product is incorrect");

    VectorND scd = a * 2.0;
    require(std::abs(scd[1] - 4.0) < 1e-12, "scalar multiplication is incorrect");

    VectorND flat = VectorND::zero2();
    require(flat.dimension() == 2, "2D vector must contain two components");
    requireThrowsInvalidDimension(3);
    requireThrowsInvalidDimension(4);
    requireThrowsInvalidDimension(5);

    bool outOfRangeThrew = false;
    try {
        (void)a[2];
    } catch (const std::out_of_range&) {
        outOfRangeThrew = true;
    }
    require(outOfRangeThrew, "index outside the vector must be rejected");

    std::cout << "VectorND tests passed\n";
    return 0;
}
