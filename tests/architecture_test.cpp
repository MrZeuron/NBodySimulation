#include "../src/app/AppController.h"
#include "../src/app/WindowSetup.h"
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
#include <type_traits>

static_assert(std::is_base_of_v<CelestialBody, Planet> &&
              std::is_base_of_v<Planet, RockyPlanet> &&
              std::is_base_of_v<CelestialBody, Star> &&
              std::is_base_of_v<Star, YellowDwarf>,
              "The body hierarchy must retain three levels");

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

void checkHierarchy(std::size_t d) {
    VectorND origin(d);
    VectorND p(d);
    VectorND v(d);
    p[0] = 10.0;
    v[1] = 1.0;
    YellowDwarf star(100, origin, VectorND(d));
    RedGiant cr(100, origin, VectorND(d));
    RockyPlanet rocky(1, p, v);
    GasGiant gas(1, p, v);
    Moon moon(1, p, v);
    Asteroid asteroid(1, p, v);
    Star baseStar(1, p, v);
    Planet basePlanet(1, p, v);
    const CelestialBody* types[] = {&star, &cr, &rocky, &gas, &moon, &asteroid,
                                    &baseStar, &basePlanet};
    Gravity2D gravity2(1);
    const GravityModel* gravity = &gravity2;
    EulerIntegrator euler;
    RK4Integrator rk4;
    VerletIntegrator verlet;
    const Integrator* methods[] = {&euler, &rk4, &verlet};

    for (const CelestialBody* type : types) {
        std::unique_ptr<CelestialBody> copy = type->clone();
        require(std::string(copy->typeName()) == type->typeName(), "clone lost dynamic type");
        require(copy->appearance().sym == type->appearance().sym, "clone lost appearance");
    }
    require(cr.appearance().r > star.appearance().r, "red giant must look larger");
    require(gas.appearance().r > rocky.appearance().r, "gas giant must look larger");
    require(gas.appearance().surface == SurfaceStyle::Banded, "gas giant lost bands");
    require(moon.appearance().surface == SurfaceStyle::Cratered, "moon lost craters");
    require(asteroid.appearance().surface == SurfaceStyle::Irregular, "asteroid lost irregular outline");
    const char symbols[] = {'Y', 'R', 'P', 'G', 'm', 'a'};
    for (int i = 0; i < 6; ++i) {
        require(types[i]->appearance().sym == symbols[i], "types must have distinct symbols");
    }

    std::vector<const CelestialBody*> inp = {&star, &gas};
    Simulation sim(inp, *gravity, euler, 0.01);
    Renderer ren;
    ren.record(sim);
    for (const Integrator* method : methods) {
        sim.setIntegrator(*method);
        sim.step();
        require(std::string(sim.body(1).typeName()) == "GasGiant", "step sliced body");
        require(sim.body(1).position()[1] > 0, "body did not move");
        ren.record(sim);
    }
    require(sim.body(1).position()[1] == sim.bodies()[1].position()[1],
            "physical snapshot and polymorphic body differ");
    double energy = sim.totalEnergy();
    double coordinate = sim.body(1).position()[0];
    ren.setScale(1.2);
    require(ren.scale() == 1.2, "view scale did not change");
    require(sim.totalEnergy() == energy && sim.body(1).position()[0] == coordinate,
            "view changed physics");
    sim.reset();
    require(sim.time() == 0 && sim.body(1).position()[1] == 0, "reset failed");
    require(std::string(sim.body(1).typeName()) == "GasGiant", "reset sliced body");
    // Внешние исходные объекты не принадлежат Simulation и не изменяются.
    require(gas.position()[1] == 0, "simulation modified source object");

    std::vector<CelestialBody> first = {star, rocky};
    std::vector<CelestialBody> second = {cr, gas};
    std::vector<VectorND> acceleration1 = gravity->calculateAccelerations(first);
    std::vector<VectorND> acceleration2 = gravity->calculateAccelerations(second);
    require(acceleration1[0][0] == acceleration2[0][0], "appearance changed gravity");

    Gravity2D stronger2(2);
    sim.setGravityModel(stronger2);
    require(sim.initialEnergy() != energy, "model switch did not update energy");
}

int main() {
    WindowSize laptopWindow = WindowSetup::fitToWorkArea(1366, 728);
    require(laptopWindow.width <= 1366 && laptopWindow.height <= 728,
            "Window does not fit the laptop work area");
    WindowSize compactWindow = WindowSetup::fitToWorkArea(1024, 560);
    require(compactWindow.width <= 1024 && compactWindow.height <= 560 &&
            compactWindow.width > 560 && compactWindow.height > 214,
            "Compact window leaves no simulation area");
    checkHierarchy(2);

    const char* typeNames[] = {
        "RockyPlanet", "GasGiant", "IceGiant", "RedDwarf", "YellowDwarf",
        "RedGiant", "Supergiant", "Asteroid", "Comet", "Meteoroid",
        "WhiteDwarf", "NeutronStar", "Pulsar", "Magnetar", "BlackHole",
        "Moon", "DwarfPlanet", "BrownDwarf"
    };
    require(bodyTypeCount() == 18 && bodyGroupCount() == 7,
            "body catalog is incomplete");
    require(bodyOption(0).m < bodyOption(1).m &&
            bodyOption(1).m < bodyOption(4).m &&
            bodyOption(14).m > bodyOption(5).m &&
            bodyOption(9).m < bodyOption(8).m &&
            bodyOption(8).m < bodyOption(7).m,
            "scene masses have an inconsistent scale");
    require(createBody(5, VectorND::zero2())->appearance().r >
            createBody(14, VectorND::zero2())->appearance().r &&
            createBody(4, VectorND::zero2())->appearance().r >
            createBody(1, VectorND::zero2())->appearance().r,
            "displayed sizes do not match body classes");
    for (int k = 0; k < bodyTypeCount(); ++k) {
        std::unique_ptr<CelestialBody> b = createBody(k, VectorND::zero2());
        require(std::string(b->typeName()) == typeNames[k],
                "catalog creates the wrong body type");
        require(std::string(b->clone()->typeName()) == typeNames[k],
                "new body clone lost its type");
        std::unique_ptr<CelestialBody> flatBody = createBody(k, VectorND::zero2());
        require(flatBody->position().dimension() == 2 &&
                std::string(flatBody->typeName()) == typeNames[k],
                "catalog cannot create this type in 2D");
        require(bodyOption(k).g >= 0 && bodyOption(k).g < bodyGroupCount(),
                "body has no valid group");
    }
    for (int g = 0; g < bodyGroupCount(); ++g) {
        int count = bodyCountInGroup(g);
        require(count > 0, "empty body group");
        for (int sl = 0; sl < count; ++sl) {
            int k = bodyTypeInGroup(g, sl);
            require(k >= 0 && bodyOption(k).g == g,
                    "group contains the wrong body");
        }
    }
    VectorND giantPosition = VectorND::zero2();
    giantPosition[0] = 5.0;
    std::vector<CelestialBody> compactPair;
    compactPair.push_back(*createBody(14, VectorND::zero2()));
    compactPair.push_back(*createBody(5, giantPosition));
    Gravity2D sceneGravity(0.2);
    std::vector<VectorND> pairAcceleration =
        sceneGravity.calculateAccelerations(compactPair);
    require(pairAcceleration[0].norm() < pairAcceleration[1].norm() &&
            pairAcceleration[1].norm() < 0.5,
            "2D attraction is outside the expected scene scale");
    AppController pairApp;
    pairApp.placeBody(14, VectorND::zero2());
    VectorND giantLaunch(2);
    giantLaunch[1] = pairApp.simulation().circularOrbitSpeed(
        pairApp.simulation().body(0).mass() + bodyOption(5).m, 5.0);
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
    Pulsar pulsar(1, VectorND::zero2(), VectorND::zero2());
    Magnetar magnetar(1, VectorND::zero2(), VectorND::zero2());
    const NeutronStar* neutronTypes[] = {&pulsar, &magnetar};
    require(std::string(neutronTypes[0]->typeName()) == "Pulsar" &&
            std::string(neutronTypes[1]->typeName()) == "Magnetar",
            "neutron star descendants lost their type");

    std::unique_ptr<Simulation> independent;
    Gravity2D lifetimeGravity(1);
    VerletIntegrator lifetimeMethod;
    {
        VectorND otherPosition(2);
        otherPosition[0] = 10.0;
        RedGiant temporaryStar(100, VectorND(2), VectorND(2));
        Moon temporaryMoon(1, otherPosition, VectorND(2));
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

    VectorND p(2);
    p[0] = 10.0;
    AppController stationaryApp;
    stationaryApp.placeBody(0, p);
    require(stationaryApp.simulation().body(0).velocity().norm() == 0.0,
            "single click should place a body at rest");
    YellowDwarf star(100, VectorND(2), VectorND(2));
    RockyPlanet planet(1, p, VectorND(2));
    AppController app;
    require(app.simulation().bodyCount() == 0, "scene must start empty");
    app.placeBody(4, VectorND::zero2());
    double expectedSpeed = app.simulation().circularOrbitSpeed(
        app.simulation().body(0).mass() + bodyOption(0).m, 10.0);
    VectorND launch(2);
    launch[1] = expectedSpeed;
    app.placeBody(0, p, launch);
    require(app.simulation().bodyCount() == 2, "placed bodies missing");
    require(std::abs(app.simulation().body(1).velocity().norm() - expectedSpeed) < 1e-12,
            "new planet lost its launch speed");
    Gravity2D orbitGravity(0.2);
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

    AppController flatApp;
    require(flatApp.simulation().dimension() == 2 && flatApp.simulation().bodyCount() == 0,
            "2D scene must start empty");
    VectorND flatPosition = VectorND::zero2();
    flatPosition[0] = 10.0;
    flatApp.placeBody(4, VectorND::zero2());
    VectorND flatLaunch(2);
    flatLaunch[1] = flatApp.simulation().circularOrbitSpeed(
        flatApp.simulation().body(0).mass() + bodyOption(0).m, 10.0);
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
    VectorND flatPull = launchRenderer.velocityFromDrag(600, 360, 660, 360);
    require(flatPull[0] < 0.0 && std::abs(flatPull[1]) < 1e-10,
            "2D catapult must launch opposite to the mouse drag");
    VectorND world = VectorND::zero2();
    require(launchRenderer.screenToWorld(600, 360, world),
            "2D placement point is not reachable");
    SetWindowSize(960, 540);
    launchRenderer.draw(flatApp.simulation(), "Верле", false, 0, false, "");
    IntegrationReadout ir;
    ir.ix = 1;
    orbit.step(&ir);
    require(ir.valid && ir.t == orbit.time(), "simulation lost its successful step readout");
    launchRenderer.draw(orbit, "Верле", false, 0, false, "", nullptr, {}, 1,
                        "", false, nullptr, 1.0, &ir);
    require(launchRenderer.massFieldAt(620, 270), "mass field is not reachable");
    launchRenderer.scrollObjectPanel(-1000);
    launchRenderer.draw(orbit, "Верле", true, 0, false, "", nullptr, {}, 1,
                        "", false, nullptr, 1.0, &ir);
    require(!launchRenderer.massFieldAt(620, 270), "scrolled field kept its old hitbox");
    launchRenderer.scrollObjectPanel(1000);
    require(launchRenderer.massFieldAt(620, 270), "mass field did not return after scrolling");
    CloseWindow();

    std::cout << "Architecture tests passed\n";
    return 0;
}
