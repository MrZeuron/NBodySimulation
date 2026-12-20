#include "Integrator.h"

#include <cmath>
#include <stdexcept>

void Integrator::recordStep(IntegrationReadout* readout,
    const std::vector<CelestialBody>& bs, const std::vector<CelestialBody>& res,
    const GravityModel& gravity, double dt,
    std::initializer_list<const std::vector<VectorND>*> vs,
    std::initializer_list<const std::vector<VectorND>*> as) const {
    if (!readout) return;
    readout->valid = false;
    std::size_t ix = readout->ix;
    if (ix >= bs.size()) return;
    readout->dt = dt;
    readout->m = bs[ix].mass();
    readout->gc = gravity.gravitationalConstant();
    readout->p0 = bs[ix].position();
    readout->v0 = bs[ix].velocity();
    readout->p1 = res[ix].position();
    readout->v1 = res[ix].velocity();
    readout->stages = 0;
    for (const auto* v : vs) readout->vs[readout->stages++] = (*v)[ix];
    int stage = 0;
    for (const auto* a : as) readout->as[stage++] = (*a)[ix];
    readout->source = -1;
    readout->pairAcceleration = VectorND(2);
    for (std::size_t j = 0; j < bs.size(); ++j) {
        if (j == ix) continue;
        VectorND a = gravity.accelerationFrom(bs[ix], bs[j]);
        if (readout->source < 0 || a.squaredNorm() > readout->pairAcceleration.squaredNorm()) {
            readout->source = static_cast<int>(j);
            readout->sourceMass = bs[j].mass();
            readout->df = bs[j].position() - bs[ix].position();
            readout->pairAcceleration = a;
        }
    }
    readout->valid = true;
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
