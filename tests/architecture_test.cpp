#include "../src/app/AppController.h"
#include "../src/domain/YellowDwarf.h"
#include "../src/domain/Pulsar.h"
#include "../src/domain/Magnetar.h"
#include "../src/domain/RedGiant.h"
#include "../src/domain/RockyPlanet.h"
#include "../src/domain/GasGiant.h"
#include "../src/domain/Moon.h"
#include "../src/domain/Asteroid.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

void checkHierarchy(std::size_t dimension) {
    VectorND origin(dimension);
    VectorND position(dimension);
    VectorND velocity(dimension);
    position[0] = 10.0;
    if (dimension == 3) position[2] = 3.0;
    velocity[1] = 1.0;
    YellowDwarf star(100, origin, VectorND(dimension));
    RedGiant red(100, origin, VectorND(dimension));
    RockyPlanet rocky(1, position, velocity);
    GasGiant gas(1, position, velocity);
    Moon moon(1, position, velocity);
    Asteroid asteroid(1, position, velocity);
    Star baseStar(1, position, velocity);
    Planet basePlanet(1, position, velocity);
    const CelestialBody* types[] = {&star, &red, &rocky, &gas, &moon, &asteroid,
                                    &baseStar, &basePlanet};
    Gravity3D gravity3(1);
    Gravity2D gravity2(1);
    const GravityModel* gravity = &gravity3;
    if (dimension == 2) gravity = &gravity2;
    EulerIntegrator euler;
    RK4Integrator rk4;
    VerletIntegrator verlet;
    const Integrator* methods[] = {&euler, &rk4, &verlet};

    for (const CelestialBody* type : types) {
        std::unique_ptr<CelestialBody> copy = type->clone();
        require(std::string(copy->typeName()) == type->typeName(), "clone lost dynamic type");
        require(copy->appearance().symbol == type->appearance().symbol, "clone lost appearance");
    }
    require(red.appearance().radius > star.appearance().radius, "red giant must look larger");
    require(gas.appearance().radius > rocky.appearance().radius, "gas giant must look larger");
    require(gas.appearance().surface == SurfaceStyle::Banded, "gas giant lost bands");
    require(moon.appearance().surface == SurfaceStyle::Cratered, "moon lost craters");
    require(asteroid.appearance().surface == SurfaceStyle::Irregular, "asteroid lost irregular outline");
    const char symbols[] = {'Y', 'R', 'P', 'G', 'm', 'a'};
    for (int i = 0; i < 6; ++i) {
        require(types[i]->appearance().symbol == symbols[i], "types must have distinct symbols");
    }

    std::vector<const CelestialBody*> input = {&star, &gas};
    Simulation simulation(input, *gravity, euler, 0.01);
    Renderer renderer;
    renderer.record(simulation);
    for (const Integrator* method : methods) {
        simulation.setIntegrator(*method);
        simulation.step();
        require(std::string(simulation.body(1).typeName()) == "GasGiant", "step sliced body");
        require(simulation.body(1).position()[1] > 0, "body did not move");
        renderer.record(simulation);
    }
    require(simulation.body(1).position()[1] == simulation.bodies()[1].position()[1],
            "physical snapshot and polymorphic body differ");
    double energy = simulation.totalEnergy();
    double coordinate = simulation.body(1).position()[0];
    renderer.rotateCamera(0.5, 0.1);
    renderer.setScale(1.2);
    require(renderer.scale() == 1.2, "view scale did not change");
    require(simulation.totalEnergy() == energy && simulation.body(1).position()[0] == coordinate,
            "view changed physics");
    simulation.reset();
    require(simulation.time() == 0 && simulation.body(1).position()[1] == 0, "reset failed");
    require(std::string(simulation.body(1).typeName()) == "GasGiant", "reset sliced body");
    // Внешние исходные объекты не принадлежат Simulation и не изменяются.
    require(gas.position()[1] == 0, "simulation modified source object");

    std::vector<CelestialBody> first = {star, rocky};
    std::vector<CelestialBody> second = {red, gas};
    std::vector<VectorND> acceleration1 = gravity->calculateAccelerations(first);
    std::vector<VectorND> acceleration2 = gravity->calculateAccelerations(second);
    require(acceleration1[0][0] == acceleration2[0][0], "appearance changed gravity");

    Gravity3D stronger3(2);
    Gravity2D stronger2(2);
    if (dimension == 3) simulation.setGravityModel(stronger3);
    else simulation.setGravityModel(stronger2);
    require(simulation.initialEnergy() != energy, "model switch did not update energy");
}

int main() {
    checkHierarchy(3);
    checkHierarchy(2);

    const char* typeNames[] = {
        "RockyPlanet", "GasGiant", "IceGiant", "RedDwarf", "YellowDwarf",
        "RedGiant", "Supergiant", "Asteroid", "Comet", "Meteoroid",
        "WhiteDwarf", "NeutronStar", "Pulsar", "Magnetar", "BlackHole",
        "Moon", "DwarfPlanet", "BrownDwarf"
    };
    require(bodyTypeCount() == 18 && bodyGroupCount() == 7,
            "body catalog is incomplete");
    require(bodyOption(0).mass < bodyOption(1).mass &&
            bodyOption(1).mass < bodyOption(4).mass &&
            bodyOption(14).mass > bodyOption(5).mass &&
            bodyOption(9).mass < bodyOption(8).mass &&
            bodyOption(8).mass < bodyOption(7).mass,
            "scene masses have an inconsistent scale");
    require(createBody(5, VectorND::zero3())->appearance().radius >
            createBody(14, VectorND::zero3())->appearance().radius &&
            createBody(4, VectorND::zero3())->appearance().radius >
            createBody(1, VectorND::zero3())->appearance().radius,
            "displayed sizes do not match body classes");
    for (int kind = 0; kind < bodyTypeCount(); ++kind) {
        std::unique_ptr<CelestialBody> body = createBody(kind, VectorND::zero3());
        require(std::string(body->typeName()) == typeNames[kind],
                "catalog creates the wrong body type");
        require(std::string(body->clone()->typeName()) == typeNames[kind],
                "new body clone lost its type");
        std::unique_ptr<CelestialBody> flatBody = createBody(kind, VectorND::zero2());
        require(flatBody->position().dimension() == 2 &&
                std::string(flatBody->typeName()) == typeNames[kind],
                "catalog cannot create this type in 2D");
        require(bodyOption(kind).group >= 0 && bodyOption(kind).group < bodyGroupCount(),
                "body has no valid group");
    }
    for (int group = 0; group < bodyGroupCount(); ++group) {
        int count = bodyCountInGroup(group);
        require(count > 0, "empty body group");
        for (int slot = 0; slot < count; ++slot) {
            int kind = bodyTypeInGroup(group, slot);
            require(kind >= 0 && bodyOption(kind).group == group,
                    "group contains the wrong body");
        }
    }
    VectorND giantPosition = VectorND::zero3();
    giantPosition[0] = 5.0;
    std::vector<CelestialBody> compactPair;
    compactPair.push_back(*createBody(14, VectorND::zero3()));
    compactPair.push_back(*createBody(5, giantPosition));
    Gravity3D sceneGravity(0.2);
    std::vector<VectorND> pairAcceleration =
        sceneGravity.calculateAccelerations(compactPair);
    require(pairAcceleration[0].norm() < pairAcceleration[1].norm() &&
            pairAcceleration[1].norm() < 0.1,
            "black hole and red giant attraction is too abrupt");
    AppController pairApp(3);
    pairApp.placeBody(14, VectorND::zero3());
    VectorND giantLaunch(3);
    giantLaunch[1] = pairApp.simulation().circularOrbitSpeed(
        pairApp.simulation().body(0).mass() + bodyOption(5).mass, 5.0);
    pairApp.placeBody(5, giantPosition, giantLaunch);
    require(pairApp.simulation().body(1).velocity().norm() > 0.0,
            "red giant lost its launch speed");
    VerletIntegrator pairMethod;
    Simulation pairOrbit(pairApp.simulation().bodies(), sceneGravity, pairMethod, 0.02);
    for (int step = 0; step < 1000; ++step) pairOrbit.step();
    require(pairOrbit.bodyCount() == 2 &&
            std::abs((pairOrbit.body(1).position() - pairOrbit.body(0).position()).norm()
                     - 5.0) < 0.1,
            "black hole and red giant orbit is unstable");
    Pulsar pulsar(1, VectorND::zero3(), VectorND::zero3());
    Magnetar magnetar(1, VectorND::zero3(), VectorND::zero3());
    const NeutronStar* neutronTypes[] = {&pulsar, &magnetar};
    require(std::string(neutronTypes[0]->typeName()) == "Pulsar" &&
            std::string(neutronTypes[1]->typeName()) == "Magnetar",
            "neutron star descendants lost their type");

    std::unique_ptr<Simulation> independent;
    Gravity3D lifetimeGravity(1);
    VerletIntegrator lifetimeMethod;
    {
        VectorND otherPosition(3);
        otherPosition[0] = 10.0;
        RedGiant temporaryStar(100, VectorND(3), VectorND(3));
        Moon temporaryMoon(1, otherPosition, VectorND(3));
        std::vector<const CelestialBody*> temporary = {&temporaryStar, &temporaryMoon};
        independent = std::make_unique<Simulation>(temporary, lifetimeGravity, lifetimeMethod, 0.01);
    }
    independent->step();
    require(std::string(independent->body(0).typeName()) == "RedGiant",
            "simulation did not retain its own body copies");
    bool nullRejected = false;
    try {
        std::vector<const CelestialBody*> invalid = {nullptr, nullptr};
        Simulation broken(invalid, lifetimeGravity, lifetimeMethod, 0.01);
    } catch (const std::invalid_argument&) {
        nullRejected = true;
    }
    require(nullRejected, "null bodies must be rejected");

    VectorND p(3);
    p[0] = 10.0;
    AppController stationaryApp(3);
    stationaryApp.placeBody(0, p);
    require(stationaryApp.simulation().body(0).velocity().norm() == 0.0,
            "single click should place a body at rest");
    YellowDwarf star(100, VectorND(3), VectorND(3));
    RockyPlanet planet(1, p, VectorND(3));
    AppController app(3);
    require(app.simulation().bodyCount() == 0, "scene must start empty");
    app.placeBody(4, VectorND::zero3());
    double expectedSpeed = app.simulation().circularOrbitSpeed(
        app.simulation().body(0).mass() + bodyOption(0).mass, 10.0);
    VectorND launch(3);
    launch[1] = expectedSpeed;
    app.placeBody(0, p, launch);
    require(app.simulation().bodyCount() == 2, "placed bodies missing");
    require(std::abs(app.simulation().body(1).velocity().norm() - expectedSpeed) < 1e-12,
            "new planet lost its launch speed");
    Gravity3D orbitGravity(0.2);
    VerletIntegrator orbitMethod;
    Simulation orbit(app.simulation().bodies(), orbitGravity, orbitMethod, 0.02);
    for (int step = 0; step < 4000; ++step) orbit.step();
    double orbitRadius = (orbit.body(1).position() - orbit.body(0).position()).norm();
    require(std::abs(orbitRadius - 10.0) < 0.1,
            "planet orbit became unstable");
    app.handleKey('2');
    app.handleKey(' ');
    app.run(1);
    require(app.simulation().time() == 0, "pause failed");
    app.handleKey(' ');
    app.run(1);
    require(app.simulation().time() > 0, "resume failed");
    app.handleKey('r');
    require(app.simulation().time() == 0, "controller reset failed");
    app.handleKey('1'); app.run(1);
    app.handleKey('3'); app.run(1);
    require(std::string(app.simulation().body(0).typeName()) == "YellowDwarf",
            "integrator switch sliced star");

    AppController flatApp(2);
    require(flatApp.simulation().dimension() == 2 && flatApp.simulation().bodyCount() == 0,
            "2D scene must start empty");
    VectorND flatPosition = VectorND::zero2();
    flatPosition[0] = 10.0;
    flatApp.placeBody(4, VectorND::zero2());
    VectorND flatLaunch(2);
    flatLaunch[1] = flatApp.simulation().circularOrbitSpeed(
        flatApp.simulation().body(0).mass() + bodyOption(0).mass, 10.0);
    flatApp.placeBody(0, flatPosition, flatLaunch);
    require(std::abs(flatApp.simulation().body(1).velocity().norm() - flatLaunch.norm()) < 1e-12,
            "2D planet lost launch velocity");
    Gravity2D flatGravity(0.2);
    Simulation flatOrbit(flatApp.simulation().bodies(), flatGravity, orbitMethod, 0.02);
    for (int step = 0; step < 4000; ++step) flatOrbit.step();
    require(std::abs((flatOrbit.body(1).position() - flatOrbit.body(0).position()).norm()
                     - 10.0) < 0.1,
            "2D planet orbit became unstable");
    flatApp.run(1);
    require(flatApp.simulation().time() > 0.0, "2D scene did not advance");

    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "Проверка запуска тела");
    Renderer launchRenderer;
    VectorND flatPull = launchRenderer.velocityFromDrag(600, 360, 660, 360, 2, 18.0);
    require(flatPull[0] < 0.0 && std::abs(flatPull[1]) < 1e-10,
            "2D catapult must launch opposite to the mouse drag");
    VectorND planeStart(3);
    VectorND planeEnd(3);
    require(launchRenderer.screenToWorld(600, 360, 3, 18.0, true, planeStart) &&
            launchRenderer.screenToWorld(660, 360, 3, 18.0, true, planeEnd),
            "3D placement plane is not reachable");
    VectorND planePull = launchRenderer.velocityFromDrag(600, 360, 660, 360,
                                                         3, 18.0, true);
    require(planePull.dot(planeEnd - planeStart) < 0.0 &&
            std::abs(planePull[2]) < 1e-10,
            "3D catapult must launch opposite to the mouse drag on its plane");
    CloseWindow();

    std::cout << "Architecture tests passed\n";
    return 0;
}
