#include "GravityModel.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

GravityModel::GravityModel(double gravitationalConstant)
    : gravitationalConstant_(gravitationalConstant) {
    if (!std::isfinite(gravitationalConstant) || gravitationalConstant <= 0.0) {
        throw std::invalid_argument("Gravitational constant must be finite and positive");
    }
}

double GravityModel::gravitationalConstant() const {
    return gravitationalConstant_;
}

double GravityModel::circularOrbitSpeed(double combinedMass, double radius) const {
    if (!std::isfinite(combinedMass) || combinedMass <= 0.0 ||
        !std::isfinite(radius) || radius <= 0.0) {
        throw std::invalid_argument("Invalid orbit parameters");
    }
    double speedSquared = gravitationalConstant_ * combinedMass;
    if (dimension() == 3) speedSquared /= radius;
    if (!std::isfinite(speedSquared)) {
        throw std::overflow_error("Orbit speed is not finite");
    }
    return std::sqrt(speedSquared);
}

std::vector<VectorND> GravityModel::calculateAccelerations(
    const std::vector<CelestialBody>& bodies) const {
    requireValidBodies(bodies);
    std::vector<VectorND> accelerations(bodies.size(), VectorND(dimension()));

    // Каждая пара даёт вклад в ускорение обоих тел.
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        for (std::size_t j = i + 1; j < bodies.size(); ++j) {
            VectorND difference = bodies[j].position() - bodies[i].position();
            double distanceSquared = requireSquaredDistance(difference);
            double effectiveSquared = std::max(distanceSquared, 1.0);
            double denominator = effectiveSquared;
            if (dimension() == 3) denominator *= std::sqrt(effectiveSquared);
            if (!std::isfinite(denominator) || denominator <= 0.0) {
                throw std::overflow_error("Distance is too small for gravity calculation");
            }

            double factor = gravitationalConstant_ / denominator;
            if (!std::isfinite(factor)) {
                throw std::overflow_error("Acceleration is too large");
            }

            accelerations[i] += difference * (factor * bodies[j].mass());
            accelerations[j] -= difference * (factor * bodies[i].mass());
        }
    }

    for (std::size_t i = 0; i < bodies.size(); ++i) {
        for (std::size_t axis = 0; axis < dimension(); ++axis) {
            if (!std::isfinite(accelerations[i][axis])) {
                throw std::overflow_error("Acceleration is not finite");
            }
        }
    }
    return accelerations;
}

double GravityModel::potentialEnergy(
    const std::vector<CelestialBody>& bodies) const {
    requireValidBodies(bodies);

    double energy = 0.0;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        for (std::size_t j = i + 1; j < bodies.size(); ++j) {
            VectorND difference = bodies[j].position() - bodies[i].position();
            double distanceSquared = requireSquaredDistance(difference);
            double pairEnergy;
            if (distanceSquared < 1.0) {
                pairEnergy = gravitationalConstant_ * bodies[i].mass() * bodies[j].mass() *
                             (distanceSquared - (dimension() == 2 ? 1.0 : 3.0)) / 2.0;
            } else if (dimension() == 2) {
                pairEnergy = gravitationalConstant_ * bodies[i].mass() * bodies[j].mass() *
                             std::log(std::sqrt(distanceSquared));
            } else {
                pairEnergy = -gravitationalConstant_ * bodies[i].mass()
                             * bodies[j].mass() / std::sqrt(distanceSquared);
            }
            energy += pairEnergy;
            if (!std::isfinite(energy)) {
                throw std::overflow_error("Potential energy is not finite");
            }
        }
    }
    return energy;
}

void GravityModel::requireValidBodies(
    const std::vector<CelestialBody>& bodies) const {
    for (std::size_t i = 0; i < bodies.size(); ++i) {
        if (bodies[i].position().dimension() != dimension()) {
            throw std::invalid_argument("Body dimension does not match gravity model");
        }
    }
}

double GravityModel::requireSquaredDistance(const VectorND& difference) const {
    double distanceSquared = difference.squaredNorm();
    if (!std::isfinite(distanceSquared)) {
        throw std::domain_error("Distance is not finite");
    }
    return distanceSquared;
}

GravityModel::~GravityModel() {
}
