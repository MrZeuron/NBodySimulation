#pragma once

#include "Integrator.h"

class RK4Integrator : public Integrator {
public:
    std::vector<CelestialBody> step(
        const std::vector<CelestialBody>& bs,
        const GravityModel& gravity,
        double dt, IntegrationReadout* readout = nullptr) const override;
};
