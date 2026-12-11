#include "GravityModel.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

GravityModel::GravityModel(double gc)
    : gc(gc) {
    if (!std::isfinite(gc) || gc <= 0.0) {
        throw std::invalid_argument("Gravitational constant must be finite and positive");
    }
}

double GravityModel::gravitationalConstant() const {
    return gc;
}

double GravityModel::circularOrbitSpeed(double mc, double r) const {
    if (!std::isfinite(mc) || mc <= 0.0 ||
        !std::isfinite(r) || r <= 0.0) {
        throw std::invalid_argument("Invalid orbit parameters");
    }
    double speedSquared = gc * mc;
    if (!std::isfinite(speedSquared)) {
        throw std::overflow_error("Orbit speed is not finite");
    }
    return std::sqrt(speedSquared);
}

std::vector<VectorND> GravityModel::calculateAccelerations(
    const std::vector<CelestialBody>& bs) const {
    requireValidBodies(bs);
    std::vector<VectorND> accelerations(bs.size(), VectorND(dimension()));

    // Каждая пара даёт вклад в ускорение обоих тел.
    for (std::size_t i = 0; i < bs.size(); ++i) {
        for (std::size_t j = i + 1; j < bs.size(); ++j) {
            VectorND df = bs[j].position() - bs[i].position();
            double distanceSquared = requireSquaredDistance(df);
            double effectiveSquared = std::max(distanceSquared, 1.0);
            double denominator = effectiveSquared;
            if (!std::isfinite(denominator) || denominator <= 0.0) {
                throw std::overflow_error("Distance is too small for gravity calculation");
            }

            double factor = gc / denominator;
            if (!std::isfinite(factor)) {
                throw std::overflow_error("Acceleration is too large");
            }

            accelerations[i] += df * (factor * bs[j].mass());
            accelerations[j] -= df * (factor * bs[i].mass());
        }
    }

    for (std::size_t i = 0; i < bs.size(); ++i) {
        for (std::size_t ax = 0; ax < dimension(); ++ax) {
            if (!std::isfinite(accelerations[i][ax])) {
                throw std::overflow_error("Acceleration is not finite");
            }
        }
    }
    return accelerations;
}

double GravityModel::potentialEnergy(
    const std::vector<CelestialBody>& bs) const {
    requireValidBodies(bs);

    double energy = 0.0;
    for (std::size_t i = 0; i < bs.size(); ++i) {
        for (std::size_t j = i + 1; j < bs.size(); ++j) {
            VectorND df = bs[j].position() - bs[i].position();
            double distanceSquared = requireSquaredDistance(df);
            double pairEnergy;
            if (distanceSquared < 1.0) {
                pairEnergy = gc * bs[i].mass() * bs[j].mass() *
                             (distanceSquared - 1.0) / 2.0;
            } else {
                pairEnergy = gc * bs[i].mass() * bs[j].mass() *
                             std::log(std::sqrt(distanceSquared));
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
    const std::vector<CelestialBody>& bs) const {
    for (std::size_t i = 0; i < bs.size(); ++i) {
        if (bs[i].position().dimension() != dimension()) {
            throw std::invalid_argument("Body dimension does not match gravity model");
        }
    }
}

double GravityModel::requireSquaredDistance(const VectorND& df) const {
    double distanceSquared = df.squaredNorm();
    if (!std::isfinite(distanceSquared)) {
        throw std::domain_error("Distance is not finite");
    }
    return distanceSquared;
}

GravityModel::~GravityModel() {
}
