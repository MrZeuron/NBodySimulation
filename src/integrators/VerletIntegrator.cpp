#include "VerletIntegrator.h"

std::vector<CelestialBody> VerletIntegrator::step(
    const std::vector<CelestialBody>& bs,
    const GravityModel& gravity,
    double dt, IntegrationReadout* readout) const {
    requireValidStep(dt);

    std::vector<VectorND> oldAccelerations = accelerationsOf(bs, gravity);
    std::vector<CelestialBody> predicted;

    // Сначала вычисляем все новые положения из одного исходного состояния.
    for (std::size_t i = 0; i < bs.size(); ++i) {
        VectorND p = bs[i].position()
                            + bs[i].velocity() * dt
                            + oldAccelerations[i] * (dt * dt / 2.0);
        predicted.push_back(CelestialBody(
            bs[i].mass(), p, bs[i].velocity()));
    }

    std::vector<VectorND> newAccelerations = accelerationsOf(predicted, gravity);
    std::vector<CelestialBody> res;
    for (std::size_t i = 0; i < bs.size(); ++i) {
        VectorND v = bs[i].velocity()
                            + (oldAccelerations[i] + newAccelerations[i])
                            * (dt / 2.0);
        res.push_back(CelestialBody(
            bs[i].mass(), predicted[i].position(), v));
    }
    if (readout) {
        auto velocities = velocitiesOf(bs);
        recordStep(readout, bs, res, gravity, dt,
                   {&velocities, &velocities}, {&oldAccelerations, &newAccelerations});
    }
    return res;
}
