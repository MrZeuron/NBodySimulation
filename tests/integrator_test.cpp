#include "EulerIntegrator.h"
#include "Gravity2D.h"
#include "RK4Integrator.h"
#include "VerletIntegrator.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

// Простая модель с постоянным ускорением проверяет формулы трёх методов.
class ConstantAcceleration : public GravityModel {
public:
    ConstantAcceleration(std::size_t d, double a)
        : d1(d), acceleration_(a) {
    }

    std::size_t dimension() const override {
        return d1;
    }

    std::vector<VectorND> calculateAccelerations(
        const std::vector<CelestialBody>& bs) const override {
        std::vector<VectorND> res(bs.size(), VectorND(d1));
        for (std::size_t i = 0; i < res.size(); ++i) {
            res[i][d1 - 1] = acceleration_;
        }
        return res;
    }

    double potentialEnergy(const std::vector<CelestialBody>&) const override {
        return 0.0;
    }

private:
    std::size_t d1;
    double acceleration_;
};

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

void checkStep(const Integrator& integrator, std::size_t d,
               double expectedPosition) {
    VectorND p(d);
    VectorND v(d);
    v[d - 1] = 2.0;

    std::vector<CelestialBody> bs;
    bs.push_back(CelestialBody(1.0, p, v));
    ConstantAcceleration gravity(d, 3.0);

    std::vector<CelestialBody> res = integrator.step(bs, gravity, 0.5);
    require(res.size() == 1, "integrator changed body count");
    require(std::abs(res[0].position()[d - 1] - expectedPosition) < 1e-12,
            "integrator position is incorrect");
    require(std::abs(res[0].velocity()[d - 1] - 3.5) < 1e-12,
            "integrator velocity is incorrect");
    require(bs[0].position()[d - 1] == 0.0,
            "integrator changed the original state");
}

void checkGravityStep(const Integrator& integrator, const GravityModel& gravity) {
    std::size_t ax = gravity.dimension() - 1;
    VectorND firstPosition(gravity.dimension());
    VectorND secondPosition(gravity.dimension());
    secondPosition[ax] = 2.0;
    VectorND v(gravity.dimension());

    std::vector<CelestialBody> bs;
    bs.push_back(CelestialBody(1.0, firstPosition, v));
    bs.push_back(CelestialBody(1.0, secondPosition, v));

    std::vector<CelestialBody> res = integrator.step(bs, gravity, 0.1);
    require(res[0].velocity()[ax] > 0.0,
            "first body must move toward the second body");
    require(res[1].velocity()[ax] < 0.0,
            "second body must move toward the first body");
    require(bs[0].position()[ax] == 0.0,
            "gravity step changed the original state");
}

int main() {
    EulerIntegrator euler;
    RK4Integrator rk4;
    VerletIntegrator verlet;

    checkStep(euler, 2, 1.0);
    checkStep(rk4, 2, 1.375);
    checkStep(verlet, 2, 1.375);

    Gravity2D gravity2(1.0);
    checkGravityStep(euler, gravity2);
    checkGravityStep(rk4, gravity2);
    checkGravityStep(verlet, gravity2);

    std::vector<CelestialBody> emptyBodies;
    ConstantAcceleration gravity(2, 3.0);
    bool invalidStepRejected = false;
    try {
        euler.step(emptyBodies, gravity, 0.0);
    } catch (const std::invalid_argument&) {
        invalidStepRejected = true;
    }
    require(invalidStepRejected, "zero time step must be rejected");

    std::cout << "Integrator tests passed\n";
    return 0;
}
