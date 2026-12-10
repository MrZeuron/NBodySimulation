#include "Integrator.h"

#include <cmath>
#include <stdexcept>

Integrator::~Integrator() {
}

void Integrator::requireValidStep(double dt) const {
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("Time step must be finite and positive");
    }
}

std::vector<VectorND> Integrator::accelerationsOf(
    const std::vector<CelestialBody>& bs,
    const GravityModel& gravity) const {
    std::vector<VectorND> accelerations = gravity.calculateAccelerations(bs);
    if (accelerations.size() != bs.size()) {
        throw std::invalid_argument("Acceleration count does not match body count");
    }
    return accelerations;
}


std::vector<VectorND> Integrator::velocitiesOf(
    const std::vector<CelestialBody>& bs) const {
    std::vector<VectorND> velocities;
    for (std::size_t i = 0; i < bs.size(); ++i) {
        velocities.push_back(bs[i].velocity());
    }
    return velocities;
}

std::vector<CelestialBody> Integrator::makeStage(
    const std::vector<CelestialBody>& bs,
    const std::vector<VectorND>& ps,
    const std::vector<VectorND>& vs,
    double dtS) const {
    if (ps.size() != bs.size() ||
        vs.size() != bs.size()) {
        throw std::invalid_argument("Stage data does not match body count");
    }

    std::vector<CelestialBody> stage;
    for (std::size_t i = 0; i < bs.size(); ++i) {
        VectorND p = bs[i].position() + ps[i] * dtS;
        VectorND v = bs[i].velocity() + vs[i] * dtS;
        stage.push_back(CelestialBody(bs[i].mass(), p, v));
    }
    return stage;
}
