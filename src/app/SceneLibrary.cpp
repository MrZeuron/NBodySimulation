#include "SceneLibrary.h"
#include "../domain/BodyCatalog.h"
#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>

namespace {
constexpr std::size_t MAX_BODIES = 256;
constexpr std::size_t MAX_SCENE_BYTES = 8 * 1024 * 1024;

bool validText(const std::string& n, std::size_t limit) {
    if (n.size() > limit) return false;
    for (unsigned char ch : n) {
        if (ch < 32 || ch == 127) return false;
    }
    return true;
}

void validate(const SceneData& scene) {
    if (scene.n.empty() || !validText(scene.n, 80) ||
        scene.bs.size() > MAX_BODIES) {
        throw std::invalid_argument("Invalid scene name or body count");
    }
    if (scene.notes.size() > 32000) throw std::invalid_argument("Notebook is too large");
    for (unsigned char ch : scene.notes) {
        if ((ch < 32 && ch != '\n' && ch != '\t') || ch == 127) throw std::invalid_argument("Invalid notebook text");
    }
    DrawingBoard board;
    board.restore(scene.drawings);
    for (const SceneBody& b : scene.bs) {
        if (b.k < 0 || b.k >= bodyTypeCount() || !std::isfinite(b.m) || b.m <= 0 ||
            !std::isfinite(b.x) || !std::isfinite(b.y) ||
            !std::isfinite(b.vx) || !std::isfinite(b.vy) || !validText(b.n, 40)) {
            throw std::invalid_argument("Invalid scene body");
        }
    }
    for (std::size_t ix = 0; ix < scene.bs.size(); ++ix) {
        for (std::size_t j = ix + 1; j < scene.bs.size(); ++j) {
            if (scene.bs[ix].x == scene.bs[j].x &&
                scene.bs[ix].y == scene.bs[j].y) {
                throw std::invalid_argument("Overlapping scene body positions");
            }
        }
    }
}

SceneData blackHoleSystem() {
    SceneData scene{"Чёрная дыра и планетная система", {}};
    constexpr double massHole = 8.0;
    constexpr double massStar = 1.0;
    constexpr double distance = 120.0;
    constexpr double gravity = 0.2;
    const double omega = std::sqrt(gravity * (massHole + massStar) /
                                   (distance * distance * distance));
    const double holeX = -distance * massStar / (massHole + massStar);
    const double starX = distance * massHole / (massHole + massStar);
    const double holeVy = omega * holeX;
    const double starVy = omega * starX;
    scene.bs.push_back({14, massHole, holeX, 0, 0, holeVy, "Чёрная дыра"});
    scene.bs.push_back({4, massStar, starX, 0, 0, starVy, "Звезда"});
    const double radii[] = {2.4, 5.0, 7.5};
    const double angles[] = {0.0, 2.0943951023931953, 4.1887902047863905};
    const int kinds[] = {0, 2, 1};
    const char* names[] = {"Внутренняя", "Средняя", "Внешняя"};
    for (int ix = 0; ix < 3; ++ix) {
        const double r = radii[ix];
        const double angle = angles[ix];
        const double speed = std::sqrt(gravity * (massStar + bodyOption(kinds[ix]).m) / r);
        scene.bs.push_back({kinds[ix], bodyOption(kinds[ix]).m,
                            starX + r * std::cos(angle), r * std::sin(angle),
                            -speed * std::sin(angle), starVy + speed * std::cos(angle),
                            names[ix]});
    }
    return scene;
}
}

std::vector<SceneData> SceneLibrary::presets() {
    return {
        blackHoleSystem(),
        {"Звезда и две планеты", {
            {4, 1.0, 0, 0, 0, 0, "Звезда"},
            {0, 0.000003, 5, 0, 0, std::sqrt(0.2 / 5), "Внутренняя"},
            {1, 0.001, -9, 0, 0, -std::sqrt(0.2 / 9), "Внешняя"}
        }},
        {"Двойная звезда", {
            {3, 0.2, -6, 0, 0, -std::sqrt(0.2 * 0.4 / 12) / 2, "Красный карлик"},
            {3, 0.2, 6, 0, 0, std::sqrt(0.2 * 0.4 / 12) / 2, "Красный карлик"}
        }}
    };
}

SceneData SceneLibrary::snapshot(const Simulation& sim, const std::string& n) {
    SceneData scene{n, {}};
    for (std::size_t ix = 0; ix < sim.bodyCount(); ++ix) {
        const CelestialBody& b = sim.body(ix);
        scene.bs.push_back({bodyTypeOf(b), b.mass(), b.position()[0],
                            b.position()[1], b.velocity()[0], b.velocity()[1], b.name()});
    }
    validate(scene);
    return scene;
}

std::filesystem::path SceneLibrary::directory() {
    const std::string directoryUtf8 = GetApplicationDirectory();
    std::u8string directoryPath;
    directoryPath.reserve(directoryUtf8.size());
    for (unsigned char byte : directoryUtf8) {
        directoryPath.push_back(static_cast<char8_t>(byte));
    }
    return std::filesystem::path(directoryPath) / "projects";
}

std::vector<std::filesystem::path> SceneLibrary::savedFiles() {
    std::vector<std::filesystem::path> files;
    const auto dir = directory();
    if (!std::filesystem::exists(dir)) return files;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".scene") {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

void SceneLibrary::save(const SceneData& scene) {
    validate(scene);
    const auto dir = directory();
    std::filesystem::create_directories(dir);
    std::filesystem::path path;
    for (int ix = 1; ix <= 9999; ++ix) {
        path = dir / ("scene-" + std::to_string(ix) + ".scene");
        if (!std::filesystem::exists(path)) break;
        if (ix == 9999) throw std::runtime_error("Scene storage is full");
    }
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot create scene file");
    out << "SIMSCENE 2\n" << std::quoted(scene.n) << '\n' << scene.bs.size() << '\n';
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (const SceneBody& b : scene.bs) {
        out << b.k << ' ' << b.m << ' ' << b.x << ' ' << b.y << ' '
            << b.vx << ' ' << b.vy << ' ' << std::quoted(b.n) << '\n';
    }
    out << std::quoted(scene.notes) << '\n' << scene.drawings.size() << '\n';
    for (const auto& d : scene.drawings) {
        out << static_cast<int>(d.tool) << ' ' << d.ps.size();
        for (const auto& p : d.ps) out << ' ' << p[0] << ' ' << p[1];
        out << '\n';
    }
    out.close();
    if (!out) {
        std::filesystem::remove(path);
        throw std::runtime_error("Cannot finish scene file");
    }
}

SceneData SceneLibrary::load(const std::filesystem::path& path) {
    if (std::filesystem::file_size(path) > MAX_SCENE_BYTES) {
        throw std::invalid_argument("Scene file is too large");
    }
    std::ifstream in(path, std::ios::binary);
    std::string magic;
    int version = 0;
    if (!(in >> magic >> version) || magic != "SIMSCENE" || (version != 1 && version != 2)) {
        throw std::invalid_argument("Unsupported scene format");
    }
    SceneData scene;
    std::size_t count = 0;
    if (!(in >> std::quoted(scene.n) >> count) || count > MAX_BODIES) {
        throw std::invalid_argument("Invalid scene header");
    }
    for (std::size_t ix = 0; ix < count; ++ix) {
        SceneBody b{};
        if (!(in >> b.k >> b.m >> b.x >> b.y >> b.vx >> b.vy >> std::quoted(b.n))) {
            throw std::invalid_argument("Invalid scene body");
        }
        scene.bs.push_back(b);
    }
    if (version == 2) {
        std::size_t count = 0, total = 0;
        if (!(in >> std::quoted(scene.notes) >> count) || count > DrawingBoard::MAX_DRAWINGS) {
            throw std::invalid_argument("Invalid laboratory data");
        }
        for (std::size_t ix = 0; ix < count; ++ix) {
            int kind = 0;
            std::size_t points = 0;
            if (!(in >> kind >> points) || points > DrawingBoard::MAX_POINTS ||
                total + points > DrawingBoard::MAX_POINTS) throw std::invalid_argument("Invalid construction size");
            total += points;
            Construction d{static_cast<DrawingTool>(kind), {}};
            for (std::size_t j = 0; j < points; ++j) {
                VectorND p(2);
                if (!(in >> p[0] >> p[1])) throw std::invalid_argument("Invalid construction point");
                d.ps.push_back(p);
            }
            scene.drawings.push_back(std::move(d));
        }
    }
    in >> std::ws;
    if (!in.eof()) throw std::invalid_argument("Unexpected data after scene");
    validate(scene);
    return scene;
}

std::vector<std::unique_ptr<CelestialBody>> SceneLibrary::createBodies(const SceneData& scene) {
    validate(scene);
    std::vector<std::unique_ptr<CelestialBody>> bodies;
    for (const SceneBody& b : scene.bs) {
        VectorND p = VectorND::zero2();
        VectorND v = VectorND::zero2();
        p[0] = b.x; p[1] = b.y;
        v[0] = b.vx; v[1] = b.vy;
        std::unique_ptr<CelestialBody> body = createBody(b.k, p);
        body->setMass(b.m);
        body->setVelocity(v);
        body->setName(b.n);
        bodies.push_back(std::move(body));
    }
    return bodies;
}
