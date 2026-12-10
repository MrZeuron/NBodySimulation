#include "Simulation.h"
#include "EulerIntegrator.h"
#include "RK4Integrator.h"
#include "VerletIntegrator.h"
#include "Gravity3D.h"
#include "Gravity2D.h"
#include "BodyCatalog.h"
#include "../src/visualization/NumberFormat.h"
#include "../src/visualization/ViewSettings.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    VectorND firstPosition = VectorND::zero3();
    VectorND secondPosition = VectorND::zero3();
    secondPosition[0] = 2.0;
    VectorND velocity = VectorND::zero3();

    std::vector<CelestialBody> bodies;
    bodies.push_back(CelestialBody(1.0, firstPosition, velocity));
    bodies.push_back(CelestialBody(1.0, secondPosition, velocity));

    Gravity3D gravity3(1.0);
    EulerIntegrator euler;
    VerletIntegrator verlet;
    std::vector<const CelestialBody*> empty;
    Simulation interactive(empty, gravity3, euler, 0.1);
    require(interactive.bodyCount() == 0 && interactive.totalEnergy() == 0.0,
            "empty scene is invalid");
    interactive.addBody(CelestialBody(1.0, firstPosition, velocity));
    require(interactive.bodyCount() == 1, "first body was not added");
    interactive.addBody(CelestialBody(1.0, secondPosition, velocity));
    require(interactive.bodyCount() == 2, "second body was not added");
    Simulation placement(empty, gravity3, euler, 0.1);
    placement.addBody(CelestialBody(0.001, firstPosition, velocity));
    placement.addBody(CelestialBody(0.001, firstPosition, velocity));
    require(placement.bodyCount() == 1 &&
            std::abs(placement.body(0).mass() - 0.002) < 1e-12,
            "touching bodies must merge and add their masses");
    interactive.step();
    interactive.step();
    require(interactive.body(0).position()[0] > 0.0,
            "placed bodies do not interact");
    interactive.reset();
    require(interactive.body(0).position()[0] == 0.0,
            "reset did not restore placed bodies");
    interactive.setBodyMass(0, 2.5);
    require(interactive.body(0).mass() == 2.5, "inspector mass change was lost");
    bool invalidMassRejected = false;
    try { interactive.setBodyMass(0, -1.0); }
    catch (const std::invalid_argument&) { invalidMassRejected = true; }
    require(invalidMassRejected && interactive.body(0).mass() == 2.5,
            "invalid mass changed the simulation");
    interactive.removeBody(1);
    require(interactive.bodyCount() == 1, "inspector did not delete the body");
    interactive.reset();
    require(interactive.bodyCount() == 1 && interactive.body(0).mass() == 2.5,
            "reset did not preserve edited bodies");
    Simulation simulation(bodies, gravity3, euler, 0.1);

    require(simulation.time() == 0.0, "initial simulation time is incorrect");
    require(std::abs(simulation.initialEnergy() + 0.5) < 1e-12,
            "initial energy is incorrect");
    require(std::abs(simulation.totalEnergy() + 0.5) < 1e-12,
            "current energy is incorrect");

    simulation.step();
    require(std::abs(simulation.time() - 0.1) < 1e-12,
            "simulation time was not advanced");
    require(std::abs(simulation.bodies()[0].velocity()[0] - 0.025) < 1e-12,
            "Euler step did not update the first velocity");
    require(bodies[0].velocity()[0] == 0.0,
            "simulation changed the input bodies");

    simulation.reset();
    require(simulation.time() == 0.0, "reset did not clear time");
    require(simulation.bodies()[0].velocity()[0] == 0.0,
            "reset did not restore the initial bodies");
    require(std::abs(simulation.totalEnergy() - simulation.initialEnergy()) < 1e-12,
            "reset did not restore the initial energy");

    simulation.setIntegrator(verlet);
    simulation.step();
    require(simulation.bodies()[0].position()[0] > 0.0,
            "Verlet step did not update position");
    simulation.reset();
    simulation.setTimeStep(0.05);
    simulation.step();
    require(std::abs(simulation.time() - 0.05) < 1e-12,
            "new time step was not used");

    bool invalidStepRejected = false;
    try {
        simulation.setTimeStep(0.0);
    } catch (const std::invalid_argument&) {
        invalidStepRejected = true;
    }
    require(invalidStepRejected && simulation.timeStep() == 0.05,
            "invalid time step changed the simulation");

    VectorND firstPosition2 = VectorND::zero2();
    VectorND secondPosition2 = VectorND::zero2();
    secondPosition2[1] = 2.0;
    std::vector<CelestialBody> bodies2;
    bodies2.push_back(CelestialBody(1.0, firstPosition2, VectorND::zero2()));
    bodies2.push_back(CelestialBody(1.0, secondPosition2, VectorND::zero2()));
    Gravity2D gravity2(1.0);
    RK4Integrator rk4;
    Simulation simulation2(bodies2, gravity2, rk4, 0.1);
    require(std::abs(simulation2.initialEnergy() - std::log(2.0)) < 1e-12,
            "2D initial energy is incorrect");
    simulation2.step();
    require(simulation2.bodies()[0].velocity()[1] > 0.0,
            "2D RK4 step did not move bodies toward each other");

    bool coincidentRejected = false;
    try {
        std::vector<CelestialBody> samePosition;
        samePosition.push_back(CelestialBody(1.0, firstPosition, velocity));
        samePosition.push_back(CelestialBody(1.0, firstPosition, velocity));
        Simulation invalid(samePosition, gravity3, euler, 0.1);
    } catch (const std::domain_error&) {
        coincidentRejected = true;
    }
    require(coincidentRejected, "coincident initial positions must be rejected");

    VectorND rightVelocity = VectorND::zero3();
    VectorND leftVelocity = VectorND::zero3();
    rightVelocity[0] = 1.0;
    leftVelocity[0] = -1.0;
    std::vector<CelestialBody> approaching;
    approaching.push_back(CelestialBody(1.0, firstPosition, rightVelocity));
    approaching.push_back(CelestialBody(1.0, secondPosition, leftVelocity));
    Simulation collision(approaching, gravity3, euler, 1.0);

    collision.step();
    require(collision.bodyCount() == 1 && collision.time() == 1.0,
            "meeting bodies did not merge after a step");
    require(std::abs(collision.body(0).mass() - 2.0) < 1e-12 &&
            std::abs(collision.body(0).velocity()[0]) < 1e-12,
            "collision lost mass or momentum");
    collision.reset();
    require(collision.bodyCount() == 2 && collision.time() == 0.0,
            "reset did not restore bodies before collision");

    VectorND movingVelocity = VectorND::zero3();
    movingVelocity[0] = 2.0;
    std::vector<CelestialBody> movingBodies;
    movingBodies.push_back(CelestialBody(1.0, firstPosition, movingVelocity));
    movingBodies.push_back(CelestialBody(1.0, secondPosition, VectorND::zero3()));
    Simulation movingMerge(movingBodies, gravity3, euler, 1.0);
    movingMerge.step();
    require(movingMerge.bodyCount() == 1 &&
            std::abs(movingMerge.body(0).velocity()[0] - 1.0) < 1e-12,
            "merged body did not preserve total momentum");
    double mergedPosition = movingMerge.body(0).position()[0];
    movingMerge.step();
    require(std::abs(movingMerge.body(0).position()[0] - mergedPosition - 1.0) < 1e-12,
            "merged body stopped instead of moving freely");

    VectorND distant = VectorND::zero3();
    distant[0] = 20.0;
    std::vector<CelestialBody> separableBodies;
    separableBodies.push_back(CelestialBody(1.0, firstPosition, movingVelocity));
    separableBodies.push_back(CelestialBody(1.0, distant, VectorND::zero3()));
    Simulation afterDeletion(separableBodies, gravity3, verlet, 0.1);
    afterDeletion.step();
    double remainingVelocity = afterDeletion.body(0).velocity()[0];
    double remainingPosition = afterDeletion.body(0).position()[0];
    afterDeletion.removeBody(1);
    afterDeletion.step();
    require(afterDeletion.bodyCount() == 1 &&
            std::abs(afterDeletion.body(0).velocity()[0] - remainingVelocity) < 1e-12 &&
            std::abs(afterDeletion.body(0).position()[0] - remainingPosition -
                     remainingVelocity * 0.1) < 1e-12,
            "removing the other body stopped the survivor");

    std::vector<const CelestialBody*> noBodies;
    Simulation growth(noBodies, gravity3, verlet, 0.02);
    VectorND near = VectorND::zero3();
    near[0] = 0.1;
    std::unique_ptr<CelestialBody> firstBrown = createBody(17, VectorND::zero3());
    std::unique_ptr<CelestialBody> secondBrown = createBody(17, near);
    growth.addBody(*firstBrown);
    growth.addBody(*secondBrown);
    require(growth.bodyCount() == 1 &&
            std::string(growth.body(0).typeName()) == "RedDwarf" &&
            std::abs(growth.body(0).mass() - 0.1) < 1e-12,
            "mass threshold did not promote merged brown dwarfs");

    Simulation smallMerge(noBodies, gravity3, verlet, 0.02);
    std::unique_ptr<CelestialBody> firstComet = createBody(8, VectorND::zero3());
    near[0] = 0.1;
    std::unique_ptr<CelestialBody> secondComet = createBody(8, near);
    smallMerge.addBody(*firstComet);
    smallMerge.addBody(*secondComet);
    require(smallMerge.bodyCount() == 1 &&
            std::string(smallMerge.body(0).typeName()) == "Comet",
            "collision changed type before a mass threshold");

    Simulation absorption(noBodies, gravity3, verlet, 0.02);
    std::unique_ptr<CelestialBody> hole = createBody(14, VectorND::zero3());
    near[0] = 1.0;
    std::unique_ptr<CelestialBody> giant = createBody(5, near);
    absorption.addBody(*hole);
    absorption.addBody(*giant);
    require(absorption.bodyCount() == 1 &&
            std::string(absorption.body(0).typeName()) == "BlackHole" &&
            std::abs(absorption.body(0).mass() - 9.5) < 1e-12,
            "black hole did not absorb the red giant");

    require(std::abs(bodyOption(4).mass - 1.0) < 1e-12,
            "star catalog mass changed from scene units");
    require(readableNumber(1500000.0) == "1,5 млн" &&
            readableNumber(0.000994235) == "0,000994",
            "large or small numbers are not readable");
    require(readableNumber(bodyOption(4).mass * DisplayUnits::tonnesPerMassUnit)
                .find("октлн") != std::string::npos,
            "solar mass is not shown in tonnes with a magnitude suffix");
    ViewSettings::kilometersPerHour() = true;
    require(std::abs(DisplayUnits::speedValue(10.0, ViewSettings::kilometersPerHour()) -
                     36.0 * DisplayUnits::metersPerSecondPerSpeedUnit) < 1e-8,
            "speed setting did not convert m/s to km/h");
    ViewSettings::kilometersPerHour() = false;
    require(std::abs(DisplayUnits::speedValue(10.0, ViewSettings::kilometersPerHour()) -
                     10.0 * DisplayUnits::metersPerSecondPerSpeedUnit) < 1e-8,
            "speed setting changed scene velocity");

    std::cout << "Simulation tests passed\n";
    return 0;
}
