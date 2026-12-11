#include "CelestialBody.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

// Универсальная проверка завершает тест при обнаружении ошибки.
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

// Проверяет, что тело с неверными данными нельзя создать.
void requireInvalidBody(double m, const VectorND& p,
                        const VectorND& v) {
    bool threw = false;
    try {
        CelestialBody b(m, p, v);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "invalid celestial body parameter must be rejected");
}

} // namespace

// Создаёт корректное тело, затем проверяет чтение и сеттеры.
int main() {
    VectorND p = VectorND::zero2();
    p[0] = 10.0;

    VectorND v = VectorND::zero2();
    v[1] = 2.0;

    CelestialBody b(5.0, p, v);

    require(b.mass() == 5.0, "mass was not stored");
    require(b.position()[0] == 10.0, "position was not stored");
    require(b.velocity()[1] == 2.0, "velocity was not stored");

    b.setMass(7.5);
    b.setPosition(VectorND(2, 1.0));
    b.setVelocity(VectorND(2, -1.0));

    require(b.mass() == 7.5, "mass setter is incorrect");
    require(b.position()[1] == 1.0, "position setter is incorrect");
    require(b.velocity()[0] == -1.0, "velocity setter is incorrect");

    // Отдельные случаи проверяют все ограничения валидности.
    requireInvalidBody(0.0, VectorND::zero2(), VectorND::zero2());
    requireInvalidBody(-1.0, VectorND::zero2(), VectorND::zero2());
    requireInvalidBody(std::numeric_limits<double>::infinity(),
                       VectorND::zero2(), VectorND::zero2());

    VectorND invalidPosition = VectorND::zero2();
    invalidPosition[0] = std::numeric_limits<double>::quiet_NaN();
    requireInvalidBody(1.0, invalidPosition, VectorND::zero2());

    std::cout << "CelestialBody tests passed\n";
    return 0;
}
