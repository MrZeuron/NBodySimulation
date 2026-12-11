#include "Gravity2D.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    VectorND p = VectorND::zero2();
    VectorND p1 = VectorND::zero2();
    p1[1] = 2.0;
    VectorND v = VectorND::zero2();
    std::vector<CelestialBody> bs = {CelestialBody(3.0, p, v),
                                     CelestialBody(2.0, p1, v)};
    Gravity2D gm(1.0);
    std::vector<VectorND> a = gm.calculateAccelerations(bs);
    require(std::abs(a[0][1] - 1.0) < 1e-12 &&
            std::abs(a[1][1] + 1.5) < 1e-12,
            "2D acceleration is incorrect");
    require(std::abs(gm.potentialEnergy(bs) - 6.0 * std::log(2.0)) < 1e-12,
            "2D potential energy is incorrect");

    std::vector<CelestialBody> reversed = {bs[1], bs[0]};
    std::vector<VectorND> reversedA = gm.calculateAccelerations(reversed);
    require(std::abs(reversedA[0][1] - a[1][1]) < 1e-12 &&
            std::abs(reversedA[1][1] - a[0][1]) < 1e-12,
            "body order changed acceleration");

    std::vector<CelestialBody> contact = {CelestialBody(1.0, p, v),
                                           CelestialBody(1.0, p, v)};
    require(gm.calculateAccelerations(contact)[0].norm() == 0.0 &&
            std::isfinite(gm.potentialEnergy(contact)),
            "gravity must remain finite at contact");
    p1[1] = 0.5;
    std::vector<CelestialBody> close = {CelestialBody(1.0, p, v),
                                         CelestialBody(1.0, p1, v)};
    require(std::abs(gm.calculateAccelerations(close)[0][1] - 0.5) < 1e-12 &&
            std::abs(gm.potentialEnergy(close) + 0.375) < 1e-12,
            "softened force and potential are inconsistent");
    std::cout << "GravityModel tests passed\n";
}
