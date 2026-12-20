#include "EulerIntegrator.h"

std::vector<CelestialBody> EulerIntegrator::step(
    const std::vector<CelestialBody>& bs,
    const GravityModel& gravity,
    double dt, IntegrationReadout* readout) const {
    requireValidStep(dt);

    std::vector<VectorND> velocities = velocitiesOf(bs);
    std::vector<VectorND> accelerations = accelerationsOf(bs, gravity);
    auto res = makeStage(bs, velocities, accelerations, dt);
    recordStep(readout, bs, res, gravity, dt, {&velocities}, {&accelerations});
    return res;
}
