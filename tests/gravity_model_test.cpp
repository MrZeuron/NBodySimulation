#include "Gravity3D.h"
#include "Gravity2D.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    VectorND position3 = VectorND::zero3();
    VectorND secondPosition3 = VectorND::zero3();
    secondPosition3[0] = 2.0;
    VectorND velocity3 = VectorND::zero3();

    std::vector<CelestialBody> bodies3;
    bodies3.push_back(CelestialBody(3.0, position3, velocity3));
    bodies3.push_back(CelestialBody(2.0, secondPosition3, velocity3));
    Gravity3D gravity3(1.0);

    const GravityModel& model3 = gravity3;
    std::vector<VectorND> accelerations3 = model3.calculateAccelerations(bodies3);
    require(std::abs(accelerations3[0][0] - 0.5) < 1e-12,
            "3D acceleration of the first body is incorrect");
    require(std::abs(accelerations3[1][0] + 0.75) < 1e-12,
            "3D acceleration of the second body is incorrect");
    require(std::abs(model3.potentialEnergy(bodies3) + 3.0) < 1e-12,
            "3D potential energy is incorrect");

    std::vector<CelestialBody> reversedBodies3;
    reversedBodies3.push_back(bodies3[1]);
    reversedBodies3.push_back(bodies3[0]);
    std::vector<VectorND> reversedAccelerations3 =
        gravity3.calculateAccelerations(reversedBodies3);
    require(std::abs(reversedAccelerations3[0][0] - accelerations3[1][0]) < 1e-12,
            "body order changed the first 3D acceleration");
    require(std::abs(reversedAccelerations3[1][0] - accelerations3[0][0]) < 1e-12,
            "body order changed the second 3D acceleration");

    VectorND position2 = VectorND::zero2();
    VectorND secondPosition2 = VectorND::zero2();
    secondPosition2[1] = 2.0;
    VectorND velocity2 = VectorND::zero2();

    std::vector<CelestialBody> bodies2;
    bodies2.push_back(CelestialBody(3.0, position2, velocity2));
    bodies2.push_back(CelestialBody(2.0, secondPosition2, velocity2));
    Gravity2D gravity2(1.0);

    std::vector<VectorND> accelerations2 = gravity2.calculateAccelerations(bodies2);
    require(std::abs(accelerations2[0][1] - 1.0) < 1e-12,
            "2D acceleration of the first body is incorrect");
    require(std::abs(accelerations2[1][1] + 1.5) < 1e-12,
            "2D acceleration of the second body is incorrect");
    require(std::abs(gravity2.potentialEnergy(bodies2) - 6.0 * std::log(2.0)) < 1e-12,
            "2D potential energy is incorrect");

    bool dimensionRejected = false;
    try {
        gravity2.calculateAccelerations(bodies3);
    } catch (const std::invalid_argument&) {
        dimensionRejected = true;
    }
    require(dimensionRejected, "gravity model must reject the wrong dimension");

    std::vector<CelestialBody> samePosition;
    samePosition.push_back(CelestialBody(1.0, position3, velocity3));
    samePosition.push_back(CelestialBody(1.0, position3, velocity3));
    std::vector<VectorND> contactAcceleration = gravity3.calculateAccelerations(samePosition);
    require(contactAcceleration[0].norm() == 0.0 &&
            std::isfinite(gravity3.potentialEnergy(samePosition)),
            "gravity must remain finite at contact");

    VectorND inside = VectorND::zero3();
    inside[0] = 0.5;
    std::vector<CelestialBody> closeBodies;
    closeBodies.push_back(CelestialBody(1.0, position3, velocity3));
    closeBodies.push_back(CelestialBody(1.0, inside, velocity3));
    require(std::abs(gravity3.calculateAccelerations(closeBodies)[0][0] - 0.5) < 1e-12 &&
            std::abs(gravity3.potentialEnergy(closeBodies) + 1.375) < 1e-12,
            "softened force and potential are inconsistent");

    std::cout << "GravityModel tests passed\n";
    return 0;
}
