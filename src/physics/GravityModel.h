#pragma once

#include "../domain/CelestialBody.h"

#include <vector>

// Общее правило расчёта гравитации для всей системы тел.
class GravityModel {
public:
    virtual ~GravityModel() = default;
    double gravitationalConstant() const;
    double circularOrbitSpeed(double mc, double r) const;
    VectorND accelerationFrom(const CelestialBody& b, const CelestialBody& source) const;

    virtual std::size_t dimension() const = 0;
    virtual std::vector<VectorND> calculateAccelerations(
        const std::vector<CelestialBody>& bs) const;
    virtual double potentialEnergy(const std::vector<CelestialBody>& bs) const;

protected:
    explicit GravityModel(double gc = 1.0);

private:
    double gc;
    void requireValidBodies(const std::vector<CelestialBody>& bs) const;
    double requireSquaredDistance(const VectorND& df) const;
    double pairFactor(const VectorND& df) const;
};
