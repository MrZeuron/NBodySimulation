#pragma once

#include "../simulation/Simulation.h"
#include "../lab/Construction.h"
#include <filesystem>
#include <string>
#include <vector>

struct SceneBody {
    int k;
    double m;
    double x;
    double y;
    double vx;
    double vy;
    std::string n;
};

struct SceneData {
    std::string n;
    std::vector<SceneBody> bs;
    std::vector<Construction> drawings{};
    std::string notes{};
};

namespace SceneLibrary {
    std::vector<SceneData> presets();
    SceneData snapshot(const Simulation& sim, const std::string& n);
    std::filesystem::path directory();
    std::vector<std::filesystem::path> savedFiles();
    void save(const SceneData& scene);
    SceneData load(const std::filesystem::path& path);
    std::vector<std::unique_ptr<CelestialBody>> createBodies(const SceneData& scene);
}
