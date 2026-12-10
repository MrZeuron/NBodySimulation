#include "Simulation.h"
#include "../domain/BodyCatalog.h"

#include <cmath>
#include <stdexcept>
#include <utility>

static std::vector<CelestialBody> snapshotOf(
    const std::vector<std::unique_ptr<CelestialBody>>& bodies) {
    std::vector<CelestialBody> snapshot;
    for (std::size_t i = 0; i < bodies.size(); ++i) snapshot.push_back(*bodies[i]);
    return snapshot;
}

Simulation::Simulation(const std::vector<CelestialBody>& initialBodies,
                       const GravityModel& gravity, const Integrator& integrator,
                       double timeStep)
    : gravity_(&gravity), integrator_(&integrator), timeStep_(timeStep),
      time_(0.0), initialEnergy_(0.0) {
    requireValidStep(timeStep);
    requireValidBodies(initialBodies);
    for (std::size_t i = 0; i < initialBodies.size(); ++i) {
        initialBodies_.push_back(initialBodies[i].clone());
        bodies_.push_back(initialBodies[i].clone());
    }
    initialEnergy_ = energyOf(initialBodies);
}

Simulation::Simulation(const std::vector<const CelestialBody*>& initialBodies,
                       const GravityModel& gravity, const Integrator& integrator,
                       double timeStep)
    : gravity_(&gravity), integrator_(&integrator), timeStep_(timeStep),
      time_(0.0), initialEnergy_(0.0) {
    requireValidStep(timeStep);
    for (std::size_t i = 0; i < initialBodies.size(); ++i) {
        const CelestialBody* body = initialBodies[i];
        if (body == nullptr) {
            throw std::invalid_argument("Null celestial body");
        }
        initialBodies_.push_back(body->clone());
        bodies_.push_back(body->clone());
    }
    std::vector<CelestialBody> snapshot = bodies();
    requireValidBodies(snapshot);
    initialEnergy_ = energyOf(snapshot);
}

std::vector<CelestialBody> Simulation::bodies() const {
    std::vector<CelestialBody> snapshot;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        snapshot.push_back(*bodies_[i]);
    }
    return snapshot;
}

const CelestialBody& Simulation::body(std::size_t index) const {
    if (index >= bodies_.size()) {
        throw std::out_of_range("Body index is out of range");
    }
    return *bodies_[index];
}

std::size_t Simulation::bodyCount() const {
    return bodies_.size();
}

std::size_t Simulation::dimension() const {
    return gravity_->dimension();
}

void Simulation::setGravityModel(const GravityModel& gravity) {
    if (gravity.dimension() != dimension()) {
        throw std::invalid_argument("Changing dimension requires a new initial scenario");
    }
    // Проверяем новую модель до изменения текущей симуляции.
    gravity.potentialEnergy(bodies());
    std::vector<CelestialBody> initial;
    for (std::size_t i = 0; i < initialBodies_.size(); ++i) {
        initial.push_back(*initialBodies_[i]);
    }
    double kinetic = 0.0;
    for (std::size_t i = 0; i < initial.size(); ++i) {
        kinetic += initial[i].mass() * initial[i].velocity().squaredNorm() / 2.0;
    }
    double energy = kinetic + gravity.potentialEnergy(initial);
    if (!std::isfinite(energy)) {
        throw std::overflow_error("Initial energy is not finite");
    }
    gravity_ = &gravity;
    initialEnergy_ = energy;
}

double Simulation::time() const {
    return time_;
}

double Simulation::timeStep() const {
    return timeStep_;
}

double Simulation::initialEnergy() const {
    return initialEnergy_;
}

double Simulation::totalEnergy() const {
    return energyOf(bodies());
}

double Simulation::circularOrbitSpeed(double combinedMass, double radius) const {
    return gravity_->circularOrbitSpeed(combinedMass, radius);
}

void Simulation::setTimeStep(double timeStep) {
    requireValidStep(timeStep);
    timeStep_ = timeStep;
}

void Simulation::setIntegrator(const Integrator& integrator) {
    integrator_ = &integrator;
}

void Simulation::addBody(const CelestialBody& body) {
    std::vector<std::unique_ptr<CelestialBody>> current;
    for (std::size_t i = 0; i < bodies_.size(); ++i) current.push_back(bodies_[i]->clone());
    current.push_back(body.clone());
    mergeCollisions(current);
    std::vector<CelestialBody> currentSnapshot = snapshotOf(current);
    requireValidBodies(currentSnapshot);
    energyOf(currentSnapshot);

    std::vector<std::unique_ptr<CelestialBody>> initial;
    for (std::size_t i = 0; i < initialBodies_.size(); ++i) {
        initial.push_back(initialBodies_[i]->clone());
    }
    initial.push_back(body.clone());
    mergeCollisions(initial);
    std::vector<CelestialBody> initialSnapshot = snapshotOf(initial);
    requireValidBodies(initialSnapshot);
    double energy = energyOf(initialSnapshot);
    bodies_.swap(current);
    initialBodies_.swap(initial);
    initialEnergy_ = energy;
}

void Simulation::setBodyMass(std::size_t index, double mass) {
    if (index >= bodies_.size()) throw std::out_of_range("Body index is out of range");
    std::vector<std::unique_ptr<CelestialBody>> changed;
    for (std::size_t i = 0; i < bodies_.size(); ++i) changed.push_back(bodies_[i]->clone());
    changed[index]->setMass(mass);
    double energy = energyOf(snapshotOf(changed));
    std::vector<std::unique_ptr<CelestialBody>> initial;
    for (std::size_t i = 0; i < changed.size(); ++i) initial.push_back(changed[i]->clone());
    bodies_.swap(changed);
    initialBodies_.swap(initial);
    initialEnergy_ = energy;
}

void Simulation::removeBody(std::size_t index) {
    if (index >= bodies_.size()) throw std::out_of_range("Body index is out of range");
    std::vector<std::unique_ptr<CelestialBody>> changed;
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        if (i != index) changed.push_back(bodies_[i]->clone());
    }
    double energy = energyOf(snapshotOf(changed));
    std::vector<std::unique_ptr<CelestialBody>> initial;
    for (std::size_t i = 0; i < changed.size(); ++i) initial.push_back(changed[i]->clone());
    bodies_.swap(changed);
    initialBodies_.swap(initial);
    initialEnergy_ = energy;
}

void Simulation::step() {
    std::vector<CelestialBody> updated =
        integrator_->step(bodies(), *gravity_, timeStep_);
    if (updated.size() != bodies_.size()) {
        throw std::invalid_argument("Integrator changed body count");
    }
    for (std::size_t i = 0; i < bodies_.size(); ++i) {
        if (updated[i].mass() != bodies_[i]->mass()) {
            throw std::invalid_argument("Integrator changed body mass");
        }
    }
    double nextTime = time_ + timeStep_;
    if (!std::isfinite(nextTime) || nextTime <= time_) {
        throw std::overflow_error("Simulation time cannot advance");
    }

    // Готовим новый набор целиком: при ошибке старое состояние сохраняется.
    std::vector<std::unique_ptr<CelestialBody>> nextBodies;
    for (std::size_t i = 0; i < updated.size(); ++i) {
        nextBodies.push_back(bodies_[i]->clone());
        nextBodies[i]->setState(updated[i].position(), updated[i].velocity());
    }
    mergeCollisions(nextBodies);
    std::vector<CelestialBody> nextSnapshot = snapshotOf(nextBodies);
    requireValidBodies(nextSnapshot);
    energyOf(nextSnapshot);
    bodies_.swap(nextBodies);
    time_ = nextTime;
}

void Simulation::mergeCollisions(
    std::vector<std::unique_ptr<CelestialBody>>& bodies) const {
    std::size_t i = 0;
    while (i < bodies.size()) {
        bool merged = false;
        for (std::size_t j = i + 1; j < bodies.size(); ++j) {
            VectorND offset = bodies[j]->position() - bodies[i]->position();
            double contact = bodies[i]->appearance().radius +
                             bodies[j]->appearance().radius;
            if (offset.squaredNorm() <= contact * contact) {
                bodies[i] = mergeBodies(*bodies[i], *bodies[j]);
                bodies.erase(bodies.begin() + j);
                merged = true;
                break;
            }
        }
        if (merged) i = 0;
        else ++i;
    }
}

void Simulation::reset() {
    std::vector<std::unique_ptr<CelestialBody>> restored;
    for (std::size_t i = 0; i < initialBodies_.size(); ++i) {
        restored.push_back(initialBodies_[i]->clone());
    }
    bodies_.swap(restored);
    time_ = 0.0;
}

void Simulation::requireValidStep(double timeStep) const {
    if (!std::isfinite(timeStep) || timeStep <= 0.0) {
        throw std::invalid_argument("Time step must be finite and positive");
    }
}

void Simulation::requireValidBodies(
    const std::vector<CelestialBody>& bodies) const {
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        if (bodies[i].position().dimension() != gravity_->dimension()) {
            throw std::invalid_argument("Body dimension does not match gravity model");
        }
        for (std::size_t j = i + 1; j < bodies.size(); ++j) {
            VectorND difference = bodies[j].position() - bodies[i].position();
            double distanceSquared = difference.squaredNorm();
            if (!std::isfinite(distanceSquared) || distanceSquared <= 0.0) {
                throw std::domain_error("Body positions must be distinct and finite");
            }
        }
    }
}

double Simulation::energyOf(const std::vector<CelestialBody>& bodies) const {
    double kineticEnergy = 0.0;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        kineticEnergy += bodies[i].mass() * bodies[i].velocity().squaredNorm() / 2.0;
        if (!std::isfinite(kineticEnergy)) {
            throw std::overflow_error("Kinetic energy is not finite");
        }
    }

    double energy = kineticEnergy + gravity_->potentialEnergy(bodies);
    if (!std::isfinite(energy)) {
        throw std::overflow_error("Total energy is not finite");
    }
    return energy;
}
