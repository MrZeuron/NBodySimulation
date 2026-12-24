#include "../src/simulation/Simulation.h"
#include "../src/physics/Gravity2D.h"
#include "../src/integrators/VerletIntegrator.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

int main() {
    Gravity2D gravity(0.2);
    VerletIntegrator method;
    constexpr double mass = 0.000003, a = 10, e = 0.35;
    const double mu = 0.2 * (1 + mass);
    const double r = a * (1 - e), speed = std::sqrt(mu * (2/r - 1/a));
    VectorND p(2), v(2); p[0] = r; v[1] = speed;
    std::vector<CelestialBody> bodies{CelestialBody(1, VectorND(2), v * (-mass/(1+mass))),
                                     CelestialBody(mass, p, v * (1/(1+mass)))};
    Simulation sim(bodies, gravity, method, 0.02);
    double period = 2 * std::acos(-1.0) * std::sqrt(a*a*a / mu);
    double minR = r, maxR = r, h0 = r * speed, energy = sim.totalEnergy();
    int steps = static_cast<int>(std::round(period / sim.timeStep()));
    for (int ix = 0; ix < steps; ++ix) {
        sim.step();
        if (sim.bodyCount() != 2) throw std::runtime_error("Kepler orbit collided");
        VectorND dr = sim.body(1).position() - sim.body(0).position();
        VectorND dv = sim.body(1).velocity() - sim.body(0).velocity();
        double radius = dr.norm();
        minR = std::min(minR, radius); maxR = std::max(maxR, radius);
        double h = dr[0]*dv[1] - dr[1]*dv[0];
        if (std::abs(h/h0 - 1) > 1e-9) throw std::runtime_error("Kepler equal-area law failed");
        if (std::abs(sim.totalEnergy()/energy - 1) > 1e-5) throw std::runtime_error("Orbit energy drifted");
    }
    if (std::abs(minR - a*(1-e)) > 0.001 || std::abs(maxR - a*(1+e)) > 0.001 ||
        ((sim.body(1).position() - sim.body(0).position()) - p).norm() > 0.01) {
        throw std::runtime_error("Elliptical apsides or Kepler period are incorrect");
    }
    std::cout << "Kepler ellipse, equal-area law and period tests passed\n";
}
