#pragma once

#include "../physics/GravityModel.h"
#include <array>
#include <initializer_list>

// Снимок одного настоящего шага для учебной панели. Не участвует в расчёте.
struct IntegrationReadout {
    std::size_t ix = 0;
    bool valid = false;
    double dt = 0.0;
    double t = 0.0;
    double m = 0.0;
    double gc = 0.0;
    VectorND p0{2}, v0{2}, p1{2}, v1{2};
    std::array<VectorND, 4> vs{VectorND(2), VectorND(2), VectorND(2), VectorND(2)};
    std::array<VectorND, 4> as{VectorND(2), VectorND(2), VectorND(2), VectorND(2)};
    int stages = 0;
    int source = -1;
    double sourceMass = 0.0;
    VectorND df{2};
    VectorND pairAcceleration{2};
};

// Вычисляет новое состояние всех тел за один шаг времени.
class Integrator {
public:
    virtual ~Integrator() = default;

    virtual std::vector<CelestialBody> step(
        const std::vector<CelestialBody>& bs,
        const GravityModel& gravity,
        double dt, IntegrationReadout* readout = nullptr) const = 0;

protected:
    void recordStep(IntegrationReadout* readout,
        const std::vector<CelestialBody>& bs, const std::vector<CelestialBody>& res,
        const GravityModel& gravity, double dt,
        std::initializer_list<const std::vector<VectorND>*> vs,
        std::initializer_list<const std::vector<VectorND>*> as) const;
    std::vector<VectorND> velocitiesOf(
        const std::vector<CelestialBody>& bs) const;
    std::vector<CelestialBody> makeStage(
        const std::vector<CelestialBody>& bs,
        const std::vector<VectorND>& ps,
        const std::vector<VectorND>& vs,
        double dtS) const;
    void requireValidStep(double dt) const;
    std::vector<VectorND> accelerationsOf(
        const std::vector<CelestialBody>& bs,
        const GravityModel& gravity) const;
};
