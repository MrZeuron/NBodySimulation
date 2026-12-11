#pragma once

#include "../physics/GravityModel.h"

// Вычисляет новое состояние всех тел за один шаг времени.
class Integrator {
public:
    virtual ~Integrator();

    virtual std::vector<CelestialBody> step(
        const std::vector<CelestialBody>& bs,
        const GravityModel& gravity,
        double dt) const = 0;

protected:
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
