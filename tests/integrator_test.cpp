#include "EulerIntegrator.h"
#include "Gravity2D.h"
#include "RK4Integrator.h"
#include "VerletIntegrator.h"

#include <cmath>
#include <algorithm>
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

// Подстановка в формулы панели должна воспроизводить настоящий шаг метода.
void checkReadout(const Integrator& integrator, int stages) {
    Gravity2D gravity(0.2);
    VectorND p(2), v(2);
    p[0] = 4.0;
    p[1] = -3.0;
    v[1] = 0.3;
    std::vector<CelestialBody> bs = {
        CelestialBody(2.0, VectorND(2), VectorND(2)),
        CelestialBody(0.5, p, v),
        CelestialBody(0.1, p * -1.0, v * -1.0)
    };
    IntegrationReadout ir;
    ir.ix = 1;
    auto expected = integrator.step(bs, gravity, 0.02);
    auto traced = integrator.step(bs, gravity, 0.02, &ir);
    require(ir.valid && ir.stages == stages && ir.source == 0,
            "readout missed the selected body, stages or dominant source");
    VectorND vp = ir.v0;
    VectorND a = ir.as[0];
    if (stages == 4) {
        vp = (ir.vs[0] + ir.vs[1]*2 + ir.vs[2]*2 + ir.vs[3]) * (1.0/6);
        a = (ir.as[0] + ir.as[1]*2 + ir.as[2]*2 + ir.as[3]) * (1.0/6);
    }
    VectorND p1 = ir.p0 + vp * ir.dt;
    VectorND v1 = ir.v0 + a * ir.dt;
    if (stages == 2) {
        p1 += ir.as[0] * (ir.dt * ir.dt / 2.0);
        v1 = ir.v0 + (ir.as[0] + ir.as[1]) * (ir.dt / 2.0);
    }
    require((p1 - ir.p1).norm() < 1e-12 && (v1 - ir.v1).norm() < 1e-12,
            "displayed integration formulas disagree with the actual step");
    VectorND pair = ir.df * (ir.gc * ir.sourceMass / std::pow(std::max(ir.df.norm(), 1.0), 3));
    require((pair - ir.pairAcceleration).norm() < 1e-12,
            "displayed pair force disagrees with the gravity model");
    for (std::size_t ix = 0; ix < bs.size(); ++ix) {
        require((expected[ix].position() - traced[ix].position()).norm() == 0.0 &&
                (expected[ix].velocity() - traced[ix].velocity()).norm() == 0.0,
                "recording formulas changed the simulation result");
    }
    ir.ix = bs.size();
    integrator.step(bs, gravity, 0.02, &ir);
    require(!ir.valid, "invalid selected index produced a valid readout");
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
    checkReadout(euler, 1);
    checkReadout(verlet, 2);
    checkReadout(rk4, 4);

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
