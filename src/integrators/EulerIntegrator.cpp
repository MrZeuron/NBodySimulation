#include "EulerIntegrator.h"

std::vector<CelestialBody> EulerIntegrator::step(
    const std::vector<CelestialBody>& bs,
    const GravityModel& gravity,
    double dt) const {
    requireValidStep(dt);

    std::vector<VectorND> velocities = velocitiesOf(bs);
    std::vector<VectorND> accelerations = accelerationsOf(bs, gravity);
    return makeStage(bs, velocities, accelerations, dt);
}
