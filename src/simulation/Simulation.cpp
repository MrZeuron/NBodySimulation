#include "Simulation.h"
#include "../domain/BodyCatalog.h"

#include <cmath>
#include <stdexcept>
#include <utility>

static std::vector<CelestialBody> snapshotOf(
    const std::vector<std::unique_ptr<CelestialBody>>& bs) {
    std::vector<CelestialBody> snapshot;
    for (std::size_t i = 0; i < bs.size(); ++i) snapshot.push_back(*bs[i]);
    return snapshot;
}

static std::vector<std::unique_ptr<CelestialBody>> copyBodies(
    const std::vector<std::unique_ptr<CelestialBody>>& bs) {
    std::vector<std::unique_ptr<CelestialBody>> copies;
    copies.reserve(bs.size());
    for (const auto& b : bs) copies.push_back(b->clone());
    return copies;
}

Simulation::Simulation(const std::vector<CelestialBody>& b0,
                       const GravityModel& gravity, const Integrator& integrator,
                       double dt)
    : gm(&gravity), it(&integrator), dt(dt),
      t1(0.0), e0(0.0) {
    requireValidStep(dt);
    requireValidBodies(b0);
    for (std::size_t i = 0; i < b0.size(); ++i) {
        bs0.push_back(b0[i].clone());
        bs1.push_back(b0[i].clone());
    }
    e0 = energyOf(snapshotOf(bs0));
}

Simulation::Simulation(const std::vector<const CelestialBody*>& b0,
                       const GravityModel& gravity, const Integrator& integrator,
                       double dt)
    : gm(&gravity), it(&integrator), dt(dt),
      t1(0.0), e0(0.0) {
    requireValidStep(dt);
    for (std::size_t i = 0; i < b0.size(); ++i) {
        const CelestialBody* b = b0[i];
        if (b == nullptr) {
            throw std::invalid_argument("Null celestial body");
        }
        bs0.push_back(b->clone());
        bs1.push_back(b->clone());
    }
    std::vector<CelestialBody> snapshot = bodies();
    requireValidBodies(snapshot);
    e0 = energyOf(snapshot);
}

std::vector<CelestialBody> Simulation::bodies() const {
    return snapshotOf(bs1);
}

const CelestialBody& Simulation::body(std::size_t ix) const {
    if (ix >= bs1.size()) {
        throw std::out_of_range("Body index is out of range");
    }
    return *bs1[ix];
}

std::size_t Simulation::bodyCount() const {
    return bs1.size();
}

std::size_t Simulation::dimension() const {
    return gm->dimension();
}

void Simulation::setGravityModel(const GravityModel& gravity) {
    if (gravity.dimension() != dimension()) {
        throw std::invalid_argument("Changing dimension requires a new initial scenario");
    }
    // Проверяем новую модель до изменения текущей симуляции.
    gravity.potentialEnergy(bodies());
    std::vector<CelestialBody> initial;
    for (std::size_t i = 0; i < bs0.size(); ++i) {
        initial.push_back(*bs0[i]);
    }
    double kinetic = 0.0;
    for (std::size_t i = 0; i < initial.size(); ++i) {
        kinetic += initial[i].mass() * initial[i].velocity().squaredNorm() / 2.0;
    }
    double energy = kinetic + gravity.potentialEnergy(initial);
    if (!std::isfinite(energy)) {
        throw std::overflow_error("Initial energy is not finite");
    }
    gm = &gravity;
    e0 = energy;
}

double Simulation::time() const {
    return t1;
}

double Simulation::timeStep() const {
    return dt;
}

double Simulation::initialEnergy() const {
    return e0;
}

double Simulation::totalEnergy() const {
    return energyOf(bodies());
}

double Simulation::circularOrbitSpeed(double mc, double r) const {
    return gm->circularOrbitSpeed(mc, r);
}

void Simulation::setTimeStep(double dt) {
    requireValidStep(dt);
    this->dt = dt;
}

void Simulation::setIntegrator(const Integrator& integrator) {
    it = &integrator;
}

void Simulation::addBody(const CelestialBody& b) {
    if (bs1.size() >= 256) throw std::invalid_argument("Достигнут предел: 256 тел");
    auto current = copyBodies(bs1);
    current.push_back(b.clone());
    mergeCollisions(current);
    std::vector<CelestialBody> currentSnapshot = snapshotOf(current);
    requireValidBodies(currentSnapshot);
    energyOf(currentSnapshot);

    auto initial = copyBodies(bs0);
    initial.push_back(b.clone());
    mergeCollisions(initial);
    std::vector<CelestialBody> initialSnapshot = snapshotOf(initial);
    requireValidBodies(initialSnapshot);
    double energy = energyOf(initialSnapshot);
    bs1.swap(current);
    bs0.swap(initial);
    e0 = energy;
}

void Simulation::replaceBodies(std::vector<std::unique_ptr<CelestialBody>> bs) {
    double energy = energyOf(snapshotOf(bs));
    auto initial = copyBodies(bs);
    bs1.swap(bs);
    bs0.swap(initial);
    e0 = energy;
}

void Simulation::setBodyMass(std::size_t ix, double m) {
    body(ix); // Проверка индекса до копирования и изменения состояния.
    auto changed = copyBodies(bs1);
    changed[ix]->setMass(m);
    replaceBodies(std::move(changed));
}

void Simulation::setBodyParameters(std::size_t ix, double m,
                                    const VectorND& p, const VectorND& v) {
    body(ix);
    auto changed = copyBodies(bs1);
    changed[ix]->setMass(m);
    changed[ix]->setState(p, v);
    // Ошибка ввода не должна ни перемещать тело, ни менять начальные условия.
    for (std::size_t i = 0; i < changed.size(); ++i) {
        if (i == ix) continue;
        double contact = changed[i]->appearance().r + changed[ix]->appearance().r;
        if ((changed[i]->position() - p).norm() <= contact) {
            throw std::invalid_argument("Тела пересекаются: увеличьте расстояние");
        }
    }
    requireValidBodies(snapshotOf(changed));
    replaceBodies(std::move(changed));
    t1 = 0;
}

void Simulation::captureInitialState() {
    auto initial = copyBodies(bs1);
    double energy = energyOf(bodies());
    bs0.swap(initial);
    e0 = energy;
    t1 = 0;
}

void Simulation::removeBody(std::size_t ix) {
    body(ix);
    auto changed = copyBodies(bs1);
    changed.erase(changed.begin() + ix);
    replaceBodies(std::move(changed));
}

void Simulation::step(IntegrationReadout* readout) {
    std::vector<CelestialBody> updated =
        it->step(bodies(), *gm, dt, readout);
    if (updated.size() != bs1.size()) {
        throw std::invalid_argument("Integrator changed body count");
    }
    for (std::size_t i = 0; i < bs1.size(); ++i) {
        if (updated[i].mass() != bs1[i]->mass()) {
            throw std::invalid_argument("Integrator changed body mass");
        }
    }
    double nextTime = t1 + dt;
    if (!std::isfinite(nextTime) || nextTime <= t1) {
        throw std::overflow_error("Simulation time cannot advance");
    }

    // Готовим новый набор целиком: при ошибке старое состояние сохраняется.
    std::vector<std::unique_ptr<CelestialBody>> nextBodies;
    for (std::size_t i = 0; i < updated.size(); ++i) {
        nextBodies.push_back(bs1[i]->clone());
        nextBodies[i]->setState(updated[i].position(), updated[i].velocity());
    }
    mergeCollisions(nextBodies);
    std::vector<CelestialBody> nextSnapshot = snapshotOf(nextBodies);
    requireValidBodies(nextSnapshot);
    energyOf(nextSnapshot);
    if (readout) {
        readout->valid = readout->valid && nextBodies.size() == bs1.size();
        readout->t = nextTime;
    }
    bs1.swap(nextBodies);
    t1 = nextTime;
}

void Simulation::mergeCollisions(
    std::vector<std::unique_ptr<CelestialBody>>& bs) const {
    std::size_t i = 0;
    while (i < bs.size()) {
        bool merged = false;
        for (std::size_t j = i + 1; j < bs.size(); ++j) {
            VectorND offset = bs[j]->position() - bs[i]->position();
            double contact = bs[i]->appearance().r +
                             bs[j]->appearance().r;
            if (offset.squaredNorm() <= contact * contact) {
                bs[i] = mergeBodies(*bs[i], *bs[j]);
                bs.erase(bs.begin() + j);
                merged = true;
                break;
            }
        }
        if (merged) i = 0;
        else ++i;
    }
}

void Simulation::reset() {
    auto restored = copyBodies(bs0);
    bs1.swap(restored);
    t1 = 0.0;
}

void Simulation::requireValidStep(double dt) const {
    if (!std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("Time step must be finite and positive");
    }
}

void Simulation::requireValidBodies(
    const std::vector<CelestialBody>& bs) const {
    for (std::size_t i = 0; i < bs.size(); ++i) {
        if (bs[i].position().dimension() != gm->dimension()) {
            throw std::invalid_argument("Body dimension does not match gravity model");
        }
        for (std::size_t j = i + 1; j < bs.size(); ++j) {
            VectorND df = bs[j].position() - bs[i].position();
            double distanceSquared = df.squaredNorm();
            if (!std::isfinite(distanceSquared) || distanceSquared <= 0.0) {
                throw std::domain_error("Body positions must be distinct and finite");
            }
        }
    }
}

double Simulation::energyOf(const std::vector<CelestialBody>& bs) const {
    double kineticEnergy = 0.0;
    for (std::size_t i = 0; i < bs.size(); ++i) {
        kineticEnergy += bs[i].mass() * bs[i].velocity().squaredNorm() / 2.0;
        if (!std::isfinite(kineticEnergy)) {
            throw std::overflow_error("Kinetic energy is not finite");
        }
    }

    double energy = kineticEnergy + gm->potentialEnergy(bs);
    if (!std::isfinite(energy)) {
        throw std::overflow_error("Total energy is not finite");
    }
    return energy;
}
