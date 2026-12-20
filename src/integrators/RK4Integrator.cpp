#include "RK4Integrator.h"

std::vector<CelestialBody> RK4Integrator::step(
    const std::vector<CelestialBody>& bs,
    const GravityModel& gravity,
    double dt, IntegrationReadout* readout) const {
    requireValidStep(dt);

    std::vector<VectorND> velocity1 = velocitiesOf(bs);
    std::vector<VectorND> acceleration1 = accelerationsOf(bs, gravity);

    std::vector<CelestialBody> stage2 = makeStage(
        bs, velocity1, acceleration1, dt / 2.0);
    std::vector<VectorND> velocity2 = velocitiesOf(stage2);
    std::vector<VectorND> acceleration2 = accelerationsOf(stage2, gravity);

    std::vector<CelestialBody> stage3 = makeStage(
        bs, velocity2, acceleration2, dt / 2.0);
    std::vector<VectorND> velocity3 = velocitiesOf(stage3);
    std::vector<VectorND> acceleration3 = accelerationsOf(stage3, gravity);

    std::vector<CelestialBody> stage4 = makeStage(
        bs, velocity3, acceleration3, dt);
    std::vector<VectorND> velocity4 = velocitiesOf(stage4);
    std::vector<VectorND> acceleration4 = accelerationsOf(stage4, gravity);

    std::vector<CelestialBody> res;
    for (std::size_t i = 0; i < bs.size(); ++i) {
        VectorND positionChange = velocity1[i] + velocity2[i] * 2.0
                                  + velocity3[i] * 2.0 + velocity4[i];
        VectorND velocityChange = acceleration1[i] + acceleration2[i] * 2.0
                                  + acceleration3[i] * 2.0 + acceleration4[i];

        VectorND p = bs[i].position() + positionChange * (dt / 6.0);
        VectorND v = bs[i].velocity() + velocityChange * (dt / 6.0);
        res.push_back(CelestialBody(bs[i].mass(), p, v));
    }
    recordStep(readout, bs, res, gravity, dt,
               {&velocity1, &velocity2, &velocity3, &velocity4},
               {&acceleration1, &acceleration2, &acceleration3, &acceleration4});
    return res;
}
