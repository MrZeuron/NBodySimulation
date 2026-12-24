#pragma once

#include "../integrators/Integrator.h"

// Хранит состояние системы и управляет шагом расчёта.
// Модель и интегратор должны существовать дольше объекта Simulation.
class Simulation {
public:
    Simulation(const std::vector<CelestialBody>& b0,
               const GravityModel& gravity,
               const Integrator& integrator,
               double dt);

    Simulation(const std::vector<const CelestialBody*>& b0,
               const GravityModel& gravity, const Integrator& integrator,
               double dt);

    // Численный снимок содержит только общую физическую часть.
    std::vector<CelestialBody> bodies() const;
    const CelestialBody& body(std::size_t ix) const;
    std::size_t bodyCount() const;
    std::size_t dimension() const;
    void setGravityModel(const GravityModel& gravity);
    double time() const;
    double timeStep() const;
    double initialEnergy() const;
    double totalEnergy() const;
    double circularOrbitSpeed(double mc, double r) const;

    void setTimeStep(double dt);
    void setIntegrator(const Integrator& integrator);
    void addBody(const CelestialBody& b);
    void setBodyMass(std::size_t ix, double m);
    void setBodyParameters(std::size_t ix, double m, const VectorND& p, const VectorND& v);
    void captureInitialState();
    void removeBody(std::size_t ix);
    void step(IntegrationReadout* readout = nullptr);
    void reset();

private:
    std::vector<std::unique_ptr<CelestialBody>> bs0;
    std::vector<std::unique_ptr<CelestialBody>> bs1;
    const GravityModel* gm;
    const Integrator* it;
    double dt;
    double t1;
    double e0;

    void requireValidStep(double dt) const;
    void requireValidBodies(const std::vector<CelestialBody>& bs) const;
    double energyOf(const std::vector<CelestialBody>& bs) const;
    void mergeCollisions(std::vector<std::unique_ptr<CelestialBody>>& bs) const;
    void replaceBodies(std::vector<std::unique_ptr<CelestialBody>> bs);
};
