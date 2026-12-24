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
    require(std::abs(a[0][1] - 0.5) < 1e-12 &&
            std::abs(a[1][1] + 0.75) < 1e-12,
            "2D acceleration is incorrect");
    require(std::abs(gm.potentialEnergy(bs) + 3.0) < 1e-12,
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
            std::abs(gm.potentialEnergy(close) + 1.375) < 1e-12,
            "softened force and potential are inconsistent");
    p1[1] = 4.0;
    bs[1].setPosition(p1);
    require(std::abs(gm.calculateAccelerations(bs)[0][1] - 0.125) < 1e-12,
            "doubling distance must reduce Newtonian acceleration fourfold");
    require(std::abs(gm.circularOrbitSpeed(2.0, 4.0) - std::sqrt(0.5)) < 1e-12,
            "circular speed does not satisfy centripetal acceleration");
    // Градиент потенциала согласован с силой по обе стороны границы сглаживания.
    for (double r : {0.5, 0.9999, 1.0001, 2.0, 10.0}) {
        p1[1] = r;
        std::vector<CelestialBody> pair{CelestialBody(1, p, v), CelestialBody(1, p1, v)};
        double acceleration = gm.calculateAccelerations(pair)[0][1];
        p1[1] = r + 0.000001; pair[1].setPosition(p1);
        double plus = gm.potentialEnergy(pair);
        p1[1] = r - 0.000001; pair[1].setPosition(p1);
        double minus = gm.potentialEnergy(pair);
        require(std::abs((plus - minus) / 0.000002 - acceleration) < 1e-6,
                "potential gradient disagrees with Newtonian force");
    }
    std::cout << "GravityModel tests passed\n";
}
