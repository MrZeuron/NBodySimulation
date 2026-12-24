#include "../src/app/SceneLibrary.h"
#include "../src/app/AppController.h"
#include "../src/physics/Gravity2D.h"
#include "../src/integrators/VerletIntegrator.h"
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <fstream>

int main() {
    std::vector<SceneData> presets = SceneLibrary::presets();
    if (presets.size() < 3) throw std::runtime_error("Missing prepared scenes");
    std::vector<std::unique_ptr<CelestialBody>> bodies = SceneLibrary::createBodies(presets[0]);
    std::vector<const CelestialBody*> refs;
    for (const auto& b : bodies) refs.push_back(b.get());
    Gravity2D gravity(0.2);
    VerletIntegrator integrator;
    Simulation sim(refs, gravity, integrator, 0.02);
    if (sim.bodyCount() != 5) throw std::runtime_error("Incomplete orbit scene");
    double minR[3] = {1e9, 1e9, 1e9};
    double maxR[3] = {0, 0, 0};
    // Больше полного оборота звезды вокруг чёрной дыры в ньютоновской модели.
    for (int step = 0; step < 400000; ++step) {
        sim.step();
        if (sim.bodyCount() != 5) throw std::runtime_error("Prepared bodies collided");
        double binaryDistance = (sim.body(1).position() - sim.body(0).position()).norm();
        if (binaryDistance < 118 || binaryDistance > 122) {
            throw std::runtime_error("Binary orbit drifted");
        }
        for (int ix = 0; ix < 3; ++ix) {
            double r = (sim.body(ix + 2).position() - sim.body(1).position()).norm();
            minR[ix] = std::min(minR[ix], r);
            maxR[ix] = std::max(maxR[ix], r);
        }
    }
    for (int ix = 0; ix < 3; ++ix) {
        std::cout << "planet " << ix << ": " << minR[ix] << " .. " << maxR[ix] << '\n';
    }
    if (minR[0] < 2.2 || maxR[0] > 2.7 ||
        minR[1] < 4.4 || maxR[1] > 5.6 ||
        minR[2] < 5.2 || maxR[2] > 9.5) {
        throw std::runtime_error("Planet left its orbital region");
    }
    SceneData copy = SceneLibrary::snapshot(sim, "Тестовая сцена");
    VectorND first(2), last(2); last[0] = 4; last[1] = 3;
    copy.drawings.push_back({DrawingTool::Ruler, {first, last}});
    copy.drawings.push_back({DrawingTool::Circle, {first, last}});
    copy.notes = "Расчёт\n v = sqrt(G*M/r)\n\"Проверка\" \\";
    std::vector<std::filesystem::path> before = SceneLibrary::savedFiles();
    SceneLibrary::save(copy);
    std::vector<std::filesystem::path> after = SceneLibrary::savedFiles();
    if (after.size() != before.size() + 1) throw std::runtime_error("Save failed");
    auto added = std::find_if(after.begin(), after.end(), [&before](const auto& path) {
        return std::find(before.begin(), before.end(), path) == before.end();
    });
    if (added == after.end()) throw std::runtime_error("Saved file not found");
    std::filesystem::path saved = *added;
    SceneData loaded = SceneLibrary::load(saved);
    std::filesystem::remove(saved);
    if (loaded.n != copy.n || loaded.bs.size() != copy.bs.size()) {
        throw std::runtime_error("Round trip lost scene data");
    }
    if (loaded.notes != copy.notes || loaded.drawings.size() != copy.drawings.size() ||
        loaded.drawings[0].tool != DrawingTool::Ruler || loaded.drawings[0].ps[1][1] != 3) {
        throw std::runtime_error("Round trip lost notebook or constructions");
    }
    // Старые проекты читаются, некорректные данные новой версии отвергаются.
    const auto legacy = SceneLibrary::directory() / "legacy-test.scene";
    {
        std::ofstream out(legacy);
        out << "SIMSCENE 1\n\"Legacy\"\n0\n";
    }
    if (!SceneLibrary::load(legacy).bs.empty()) throw std::runtime_error("Legacy scene failed");
    {
        std::ofstream out(legacy);
        out << "SIMSCENE 2\n\"Broken\"\n0\n\"Notes\"\n1\n3 999999999\n";
    }
    bool rejected = false;
    try { SceneLibrary::load(legacy); } catch (const std::exception&) { rejected = true; }
    std::filesystem::remove(legacy);
    if (!rejected) throw std::runtime_error("Unbounded drawing data was accepted");
    for (std::size_t ix = 0; ix < copy.bs.size(); ++ix) {
        if (loaded.bs[ix].k != copy.bs[ix].k || loaded.bs[ix].m != copy.bs[ix].m ||
            loaded.bs[ix].x != copy.bs[ix].x || loaded.bs[ix].y != copy.bs[ix].y ||
            loaded.bs[ix].vx != copy.bs[ix].vx || loaded.bs[ix].vy != copy.bs[ix].vy ||
            loaded.bs[ix].n != copy.bs[ix].n) {
            throw std::runtime_error("Round trip changed a body");
        }
    }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(1280, 720, "Проверка сохранённой сцены");
    AppController restored(loaded);
    if (restored.simulation().bodyCount() != 5) {
        throw std::runtime_error("Controller did not load the saved scene");
    }
    restored.run(2);
    CloseWindow();
    std::cout << "Scene library tests passed\n";
}
