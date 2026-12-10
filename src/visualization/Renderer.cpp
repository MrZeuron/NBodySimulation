#include "Renderer.h"
#include "Theme.h"
#include "NumberFormat.h"
#include "ViewSettings.h"
#include "../domain/BodyCatalog.h"
#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

static const char* bodyDisplayName(const CelestialBody& body) {
    static const char* types[] = {
        "RockyPlanet", "GasGiant", "IceGiant", "RedDwarf", "YellowDwarf",
        "RedGiant", "Supergiant", "Asteroid", "Comet", "Meteoroid",
        "WhiteDwarf", "NeutronStar", "Pulsar", "Magnetar", "BlackHole",
        "Moon", "DwarfPlanet", "BrownDwarf"
    };
    for (int kind = 0; kind < bodyTypeCount(); ++kind) {
        if (std::string(body.typeName()) == types[kind]) return bodyOption(kind).name;
    }
    return "Тело";
}

static Color toColor(BodyColor color, unsigned char alpha = 255) {
    return {static_cast<unsigned char>(color.red),
            static_cast<unsigned char>(color.green),
            static_cast<unsigned char>(color.blue), alpha};
}

static Vector3 worldPoint(const VectorND& position) {
    return {static_cast<float>(position[0]), static_cast<float>(position[1]),
            static_cast<float>(position[2])};
}

Renderer::Renderer() : scale_(1.0), yaw_(0.75), pitch_(0.55),
                       center2D_{0, 0}, eye3D_{18.0f, -20.0f, 16.0f},
                       expandedGroups_(bodyGroupCount(), false) {
}

void Renderer::setScale(double scale) {
    if (!std::isfinite(scale) || scale < 0.1 || scale > 5.0) {
        throw std::invalid_argument("View scale must be between 0.1 and 5");
    }
    scale_ = scale;
}

double Renderer::scale() const {
    return scale_;
}

void Renderer::rotateCamera(double horizontal, double vertical) {
    yaw_ += horizontal;
    pitch_ += vertical;
    if (pitch_ < -1.45) pitch_ = -1.45;
    if (pitch_ > 1.45) pitch_ = 1.45;
}

void Renderer::moveCamera(double forward, double right, double up,
                          double seconds, std::size_t dimension,
                          double speedMultiplier) {
    if (seconds <= 0 || !std::isfinite(seconds)) return;
    if (seconds > 0.1) seconds = 0.1;
    if (!std::isfinite(speedMultiplier) || speedMultiplier <= 0.0) return;
    double length = std::sqrt(forward * forward + right * right + up * up);
    if (length == 0) return;
    forward /= length;
    right /= length;
    up /= length;
    if (dimension == 2) {
        double distance = 10.0 * seconds * speedMultiplier / scale_;
        center2D_.x += static_cast<float>(right * distance);
        center2D_.y -= static_cast<float>(forward * distance);
    } else {
        double distance = 15.0 * seconds * speedMultiplier;
        double cosine = std::cos(yaw_);
        double sine = std::sin(yaw_);
        double level = std::cos(pitch_);
        eye3D_.x += static_cast<float>((-sine * level * forward + cosine * right) * distance);
        eye3D_.y += static_cast<float>((cosine * level * forward + sine * right) * distance);
        eye3D_.z += static_cast<float>((-std::sin(pitch_) * forward + up) * distance);
    }
}

void Renderer::clearTrails() {
    trails_.clear();
}

void Renderer::record(const Simulation& simulation) {
    trails_.resize(simulation.bodyCount());
    for (std::size_t i = 0; i < trails_.size(); ++i) {
        trails_[i].push_back(simulation.body(i).position());
        if (trails_[i].size() > 100) {
            trails_[i].erase(trails_[i].begin());
        }
    }
}

Camera2D Renderer::camera2D() const {
    Camera2D camera = {};
    camera.target = center2D_;
    camera.offset = {(groupWidth + GetScreenWidth() - panelWidth) / 2.0f,
                     (topHeight + GetScreenHeight() - paletteHeight) / 2.0f};
    camera.rotation = 0;
    camera.zoom = static_cast<float>(22.0 * scale_);
    return camera;
}

Camera3D Renderer::camera3D() const {
    float yaw = static_cast<float>(yaw_);
    float pitch = static_cast<float>(pitch_);
    Vector3 direction = {-std::sin(yaw) * std::cos(pitch),
                         std::cos(yaw) * std::cos(pitch), -std::sin(pitch)};
    Camera3D camera = {};
    camera.position = eye3D_;
    camera.target = {eye3D_.x + direction.x, eye3D_.y + direction.y,
                     eye3D_.z + direction.z};
    camera.up = {0, 0, 1};
    camera.fovy = static_cast<float>(60.0 / std::sqrt(scale_));
    if (camera.fovy < 20.0f) camera.fovy = 20.0f;
    if (camera.fovy > 110.0f) camera.fovy = 110.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

bool Renderer::project(const VectorND& position, Vector2& screen) const {
    if (position.dimension() == 2) {
        screen = GetWorldToScreen2D({static_cast<float>(position[0]),
                                     static_cast<float>(position[1])}, camera2D());
    } else {
        Camera3D camera = camera3D();
        Vector3 world = worldPoint(position);
        float facing = (world.x - camera.position.x) * (camera.target.x - camera.position.x)
                     + (world.y - camera.position.y) * (camera.target.y - camera.position.y)
                     + (world.z - camera.position.z) * (camera.target.z - camera.position.z);
        if (facing <= 0.01f) return false;
        screen = GetWorldToScreen(world, camera);
    }
    return std::isfinite(screen.x) && std::isfinite(screen.y) &&
           std::abs(screen.x) < 100000.0f && std::abs(screen.y) < 100000.0f;
}

float Renderer::bodyScreenRadius(const CelestialBody& body) const {
    float radius = static_cast<float>(body.appearance().radius * 22.0 * scale_);
    if (body.position().dimension() == 3) {
        Vector3 side = worldPoint(body.position());
        float worldRadius = static_cast<float>(body.appearance().radius);
        if (worldRadius < 0.18f) worldRadius = 0.18f;
        side.x += static_cast<float>(std::cos(yaw_) * worldRadius);
        side.y += static_cast<float>(std::sin(yaw_) * worldRadius);
        Vector2 center = GetWorldToScreen(worldPoint(body.position()), camera3D());
        Vector2 edge = GetWorldToScreen(side, camera3D());
        radius = std::hypot(edge.x - center.x, edge.y - center.y);
    }
    if (radius < 4.0f) radius = 4.0f;
    return radius;
}

bool Renderer::screenToWorld(int x, int y, std::size_t dimension, double z,
                             bool placementPlane, VectorND& position) const {
    int sceneWidth = GetScreenWidth() - panelWidth;
    int sceneBottom = GetScreenHeight() - paletteHeight;
    if (x < groupWidth || x >= sceneWidth || y < topHeight || y >= sceneBottom) {
        return false;
    }
    if (dimension != 2 && dimension != 3) return false;
    position = VectorND(dimension);
    if (dimension == 2) {
        Vector2 world = GetScreenToWorld2D({static_cast<float>(x),
                                             static_cast<float>(y)}, camera2D());
        position[0] = world.x;
        position[1] = world.y;
    } else {
        Ray ray = GetMouseRay({static_cast<float>(x), static_cast<float>(y)}, camera3D());
        double distance = z;
        if (placementPlane) {
            if (std::abs(ray.direction.z) < 0.00001f) return false;
            distance = -ray.position.z / ray.direction.z;
            if (distance <= 0.0) return false;
        }
        position[0] = ray.position.x + ray.direction.x * distance;
        position[1] = ray.position.y + ray.direction.y * distance;
        position[2] = placementPlane ? 0.0 : ray.position.z + ray.direction.z * distance;
    }
    for (std::size_t axis = 0; axis < dimension; ++axis) {
        if (!std::isfinite(position[axis])) return false;
    }
    return true;
}

VectorND Renderer::velocityFromDrag(int startX, int startY, int endX, int endY,
                                    std::size_t dimension, double placementDistance,
                                    bool placementPlane) const {
    VectorND velocity(dimension);
    if (dimension == 2) {
        Vector2 first = GetScreenToWorld2D({static_cast<float>(startX),
                                             static_cast<float>(startY)}, camera2D());
        Vector2 last = GetScreenToWorld2D({static_cast<float>(endX),
                                            static_cast<float>(endY)}, camera2D());
        velocity[0] = (first.x - last.x) * 0.1;
        velocity[1] = (first.y - last.y) * 0.1;
    } else {
        Ray first = GetMouseRay({static_cast<float>(startX), static_cast<float>(startY)}, camera3D());
        Ray last = GetMouseRay({static_cast<float>(endX), static_cast<float>(endY)}, camera3D());
        if (placementPlane) {
            if (std::abs(first.direction.z) < 0.00001f ||
                std::abs(last.direction.z) < 0.00001f) return velocity;
            double firstDistance = -first.position.z / first.direction.z;
            double lastDistance = -last.position.z / last.direction.z;
            if (firstDistance <= 0.0 || lastDistance <= 0.0) return velocity;
            velocity[0] = ((first.position.x + first.direction.x * firstDistance) -
                           (last.position.x + last.direction.x * lastDistance)) * 0.1;
            velocity[1] = ((first.position.y + first.direction.y * firstDistance) -
                           (last.position.y + last.direction.y * lastDistance)) * 0.1;
        } else {
            velocity[0] = (first.direction.x - last.direction.x) * placementDistance * 0.1;
            velocity[1] = (first.direction.y - last.direction.y) * placementDistance * 0.1;
            velocity[2] = (first.direction.z - last.direction.z) * placementDistance * 0.1;
        }
    }
    return velocity;
}

int Renderer::catalogContentHeight() const {
    int height = 48 + bodyGroupCount() * 44 + 8;
    for (int group = 0; group < bodyGroupCount(); ++group) {
        if (expandedGroups_[group]) height += bodyCountInGroup(group) * 34;
    }
    return height;
}

int Renderer::catalogMaxScroll() const {
    int viewport = GetScreenHeight() - paletteHeight - topHeight;
    return std::max(0, catalogContentHeight() - viewport);
}

void Renderer::toggleGroup(int group) {
    if (group < 0 || group >= bodyGroupCount()) return;
    expandedGroups_[group] = !expandedGroups_[group];
    catalogScroll_ = std::min(catalogScroll_, catalogMaxScroll());
}

void Renderer::scrollGroups(float wheel) {
    catalogScroll_ = std::clamp(catalogScroll_ - static_cast<int>(wheel * 48),
                                0, catalogMaxScroll());
}

int Renderer::groupAt(int x, int y) const {
    int bottom = GetScreenHeight() - paletteHeight;
    if (x < 0 || x >= groupWidth || y < topHeight + 42 || y >= bottom) return -1;
    int top = topHeight + 48 - catalogScroll_;
    for (int group = 0; group < bodyGroupCount(); ++group) {
        if (y >= top && y < top + 38) return group;
        top += 44;
        if (expandedGroups_[group]) top += bodyCountInGroup(group) * 34;
    }
    return -1;
}

int Renderer::bodyItemAt(int x, int y) const {
    int bottom = GetScreenHeight() - paletteHeight;
    if (x < 0 || x >= groupWidth || y < topHeight + 42 || y >= bottom) return -1;
    int top = topHeight + 48 - catalogScroll_;
    for (int group = 0; group < bodyGroupCount(); ++group) {
        top += 44;
        if (!expandedGroups_[group]) continue;
        for (int slot = 0; slot < bodyCountInGroup(group); ++slot) {
            if (y >= top && y < top + 30) return bodyTypeInGroup(group, slot);
            top += 34;
        }
    }
    return -1;
}

bool Renderer::timeScaleAt(int x, int y, double& fraction) const {
    int left = groupWidth + 32;
    int right = GetScreenWidth() - panelWidth - 32;
    int top = GetScreenHeight() - paletteHeight;
    if (x < left - 12 || x > right + 12 || y < top + 38 || y > top + 82) return false;
    fraction = std::clamp(static_cast<double>(x - left) / (right - left), 0.0, 1.0);
    return true;
}

int Renderer::integratorAt(int x, int y, std::size_t dimension) const {
    int top = GetScreenHeight() - paletteHeight + 90;
    if (y < top || y >= top + 40) return -1;
    int left = groupWidth + 16;
    int width = GetScreenWidth() - panelWidth - groupWidth - 32;
    int count = dimension == 3 ? 4 : 3;
    int cell = (width - (count - 1) * 8) / count;
    for (int index = 0; index < 3; ++index) {
        int bx = left + index * (cell + 8);
        if (x >= bx && x < bx + cell) return index;
    }
    return -1;
}

bool Renderer::exitButtonAt(int x, int y) const {
    return x >= GetScreenWidth() - 112 && x < GetScreenWidth() - 12 &&
           y >= 12 && y < 51;
}

bool Renderer::menuButtonAt(int x, int y) const {
    return x >= GetScreenWidth() - 230 && x < GetScreenWidth() - 122 &&
           y >= 12 && y < 51;
}

bool Renderer::pauseButtonAt(int x, int y) const {
    return x >= 10 && x < groupWidth - 10 &&
           y >= GetScreenHeight() - paletteHeight + 40 &&
           y < GetScreenHeight() - paletteHeight + 82;
}

bool Renderer::resetButtonAt(int x, int y) const {
    return x >= 10 && x < groupWidth - 10 &&
           y >= GetScreenHeight() - paletteHeight + 92 &&
           y < GetScreenHeight() - paletteHeight + 134;
}

bool Renderer::massFieldAt(int x, int y) const {
    return x >= GetScreenWidth() - panelWidth + 18 && x < GetScreenWidth() - 18 &&
           y >= topHeight + 197 && y < topHeight + 233;
}

bool Renderer::applyMassAt(int x, int y) const {
    return x >= GetScreenWidth() - panelWidth + 18 &&
           x < GetScreenWidth() - panelWidth + 178 &&
           y >= topHeight + 241 && y < topHeight + 275;
}

bool Renderer::deleteBodyAt(int x, int y) const {
    return x >= GetScreenWidth() - panelWidth + 190 && x < GetScreenWidth() - 18 &&
           y >= topHeight + 241 && y < topHeight + 275;
}

bool Renderer::placementPlaneButtonAt(int x, int y) const {
    int width = GetScreenWidth() - panelWidth - groupWidth - 32;
    int cell = (width - 24) / 4;
    int left = groupWidth + 16 + 3 * (cell + 8);
    int top = GetScreenHeight() - paletteHeight + 90;
    return x >= left && x < left + cell && y >= top && y < top + 40;
}

int Renderer::bodyAt(int x, int y, const Simulation& simulation) const {
    if (x < groupWidth || x >= GetScreenWidth() - panelWidth ||
        y < topHeight || y >= GetScreenHeight() - paletteHeight) return -1;
    int found = -1;
    float best = 1000000.0f;
    for (std::size_t i = 0; i < simulation.bodyCount(); ++i) {
        Vector2 screen;
        if (!project(simulation.body(i).position(), screen)) continue;
        float radius = bodyScreenRadius(simulation.body(i));
        if (radius < 10.0f) radius = 10.0f;
        float dx = screen.x - x;
        float dy = screen.y - y;
        float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= radius + 5.0f && distance < best) {
            found = static_cast<int>(i);
            best = distance;
        }
    }
    return found;
}

void Renderer::drawBackground(std::size_t dimension, bool placementPlane) const {
    if (dimension == 2) {
        if (!ViewSettings::grid2D()) return;
        Camera2D camera = camera2D();
        float targetPixels = scale_ < 1.0 ? 80.0f + 50.0f * (1.0f - scale_) : 80.0f;
        float step = 1.0f;
        while (step * camera.zoom < targetPixels) step *= 2.0f;
        Vector2 a = GetScreenToWorld2D({static_cast<float>(groupWidth),
                                         static_cast<float>(topHeight)}, camera);
        Vector2 b = GetScreenToWorld2D({static_cast<float>(GetScreenWidth() - panelWidth),
                                         static_cast<float>(GetScreenHeight() - paletteHeight)}, camera);
        float left = std::min(a.x, b.x);
        float right = std::max(a.x, b.x);
        float top = std::min(a.y, b.y);
        float bottom = std::max(a.y, b.y);
        for (float x = std::floor(left / step) * step; x <= right; x += step) {
            DrawLineEx({x, top}, {x, bottom}, 1.0f / camera.zoom,
                       std::abs(x) < step * 0.1f ? Theme::accent : Theme::grid);
        }
        for (float y = std::floor(top / step) * step; y <= bottom; y += step) {
            DrawLineEx({left, y}, {right, y}, 1.0f / camera.zoom,
                       std::abs(y) < step * 0.1f ? Theme::muted : Theme::grid);
        }
    } else {
        if (ViewSettings::grid3D()) {
            float step = 1.0f;
            while (step * scale_ < 2.0) step *= 2.0f;
            int halfCount = 4;
            float centerX = std::floor(eye3D_.x / step) * step;
            float centerY = std::floor(eye3D_.y / step) * step;
            float centerZ = std::floor(eye3D_.z / step) * step;
            float extent = halfCount * step;
            for (int i = -halfCount; i <= halfCount; ++i) {
                for (int j = -halfCount; j <= halfCount; ++j) {
                    int edge = std::max(std::abs(i), std::abs(j));
                    Color lattice = Fade({126, 28, 42, 255},
                                         0.22f * (halfCount + 1 - edge) / (halfCount + 1));
                    float x = centerX + i * step;
                    float y = centerY + j * step;
                    float z = centerZ + j * step;
                    DrawLine3D({centerX - extent, y, centerZ + i * step},
                               {centerX + extent, y, centerZ + i * step}, lattice);
                    DrawLine3D({x, centerY - extent, z},
                               {x, centerY + extent, z}, lattice);
                    DrawLine3D({x, y, centerZ - extent},
                               {x, y, centerZ + extent}, lattice);
                }
            }
        }
        if (placementPlane) drawPlacementPlane();
    }
}

void Renderer::drawPlacementPlane() const {
    Camera3D camera = camera3D();
    Vector3 direction = {camera.target.x - camera.position.x,
                         camera.target.y - camera.position.y,
                         camera.target.z - camera.position.z};
    float centerX = eye3D_.x;
    float centerY = eye3D_.y;
    if (std::abs(direction.z) > 0.00001f) {
        float distance = -eye3D_.z / direction.z;
        if (distance > 0.0f && distance < 1000.0f) {
            centerX += direction.x * distance;
            centerY += direction.y * distance;
        }
    }
    const float step = 2.0f;
    const int halfCount = 9;
    centerX = std::floor(centerX / step) * step;
    centerY = std::floor(centerY / step) * step;
    float extent = halfCount * step;
    for (int i = -halfCount; i <= halfCount; ++i) {
        float fade = 0.34f * (halfCount + 1 - std::abs(i)) / (halfCount + 1);
        Color line = Fade({190, 35, 54, 255}, fade);
        float x = centerX + i * step;
        float y = centerY + i * step;
        DrawLine3D({x, centerY - extent, 0}, {x, centerY + extent, 0}, line);
        DrawLine3D({centerX - extent, y, 0}, {centerX + extent, y, 0}, line);
    }
    DrawLine3D({centerX - extent, centerY - extent, 0},
               {centerX + extent, centerY - extent, 0}, Fade(Theme::active, 0.35f));
    DrawLine3D({centerX + extent, centerY - extent, 0},
               {centerX + extent, centerY + extent, 0}, Fade(Theme::active, 0.35f));
    DrawLine3D({centerX + extent, centerY + extent, 0},
               {centerX - extent, centerY + extent, 0}, Fade(Theme::active, 0.35f));
    DrawLine3D({centerX - extent, centerY + extent, 0},
               {centerX - extent, centerY - extent, 0}, Fade(Theme::active, 0.35f));
}

void Renderer::drawTrails(std::size_t dimension) const {
    for (std::size_t i = 0; i < trails_.size(); ++i) {
        for (std::size_t j = 1; j < trails_[i].size(); ++j) {
            if (trails_[i][j].dimension() != dimension) continue;
            if (dimension == 2) {
                DrawLineEx({static_cast<float>(trails_[i][j - 1][0]),
                            static_cast<float>(trails_[i][j - 1][1])},
                           {static_cast<float>(trails_[i][j][0]),
                            static_cast<float>(trails_[i][j][1])},
                           1.0f / camera2D().zoom, Theme::trail);
            } else {
                DrawLine3D(worldPoint(trails_[i][j - 1]),
                           worldPoint(trails_[i][j]), Theme::trail);
            }
        }
    }
}

void Renderer::drawBodies(const Simulation& simulation) const {
    for (std::size_t i = 0; i < simulation.bodyCount(); ++i) {
        const CelestialBody& body = simulation.body(i);
        Appearance appearance = body.appearance();
        Color color = toColor(appearance.color);
        float radius = static_cast<float>(appearance.radius);
        float minimum = simulation.dimension() == 2
            ? static_cast<float>(4.0 / (22.0 * scale_)) : 0.18f;
        if (radius < minimum) radius = minimum;
        if (simulation.dimension() == 2) {
            Vector2 position = {static_cast<float>(body.position()[0]),
                                static_cast<float>(body.position()[1])};
            if (appearance.glow > 0.0) {
                DrawCircleV(position, radius * 1.9f, Fade(color, 0.05f));
                DrawCircleV(position, radius * 1.45f, Fade(color, 0.12f));
            }
            DrawCircleV(position, radius, color);
            DrawCircleV({position.x + radius * 0.16f, position.y + radius * 0.16f},
                        radius * 0.78f, Fade(BLACK, 0.18f));
            DrawCircleV({position.x - radius * 0.28f, position.y - radius * 0.3f},
                        radius * 0.36f, Fade(WHITE, 0.30f));
            if (appearance.surface == SurfaceStyle::Dark) {
                DrawCircleLinesV(position, radius * 1.12f, {205, 59, 55, 255});
            } else if (appearance.surface == SurfaceStyle::Banded) {
                DrawLineEx({position.x - radius * 0.85f, position.y - radius * 0.1f},
                           {position.x + radius * 0.85f, position.y - radius * 0.1f},
                           0.09f * radius, Fade(BLACK, 0.28f));
                DrawLineEx({position.x - radius * 0.7f, position.y + radius * 0.35f},
                           {position.x + radius * 0.7f, position.y + radius * 0.35f},
                           0.07f * radius, Fade(WHITE, 0.20f));
            } else if (appearance.surface == SurfaceStyle::Cratered) {
                DrawCircleV({position.x + radius * 0.38f, position.y - radius * 0.18f},
                            radius * 0.13f, Fade(BLACK, 0.3f));
                DrawCircleV({position.x - radius * 0.2f, position.y + radius * 0.4f},
                            radius * 0.10f, Fade(BLACK, 0.25f));
            }
        } else {
            Vector3 position = worldPoint(body.position());
            if (appearance.glow > 0.0) {
                DrawSphereWires(position, radius * 1.25f, 10, 12, Fade(color, 0.35f));
            }
            DrawSphereEx(position, radius, 16, 24, color);
            if (appearance.surface == SurfaceStyle::Dark) {
                DrawSphereWires(position, radius * 1.12f, 10, 12, {205, 59, 55, 255});
            } else if (appearance.surface == SurfaceStyle::Banded) {
                float band = radius * 0.3f;
                float bandRadius = radius * 0.95f;
                DrawCircle3D({position.x, position.y, position.z - band},
                             bandRadius, {1, 0, 0}, 90, Fade(BLACK, 0.45f));
                DrawCircle3D({position.x, position.y, position.z + band},
                             bandRadius, {1, 0, 0}, 90, Fade(WHITE, 0.35f));
            } else if (appearance.surface == SurfaceStyle::Cratered) {
                float dx = eye3D_.x - position.x;
                float dy = eye3D_.y - position.y;
                float dz = eye3D_.z - position.z;
                float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                if (distance > 0.001f) {
                    DrawSphere({position.x + dx / distance * radius * 0.94f,
                                position.y + dy / distance * radius * 0.94f,
                                position.z + dz / distance * radius * 0.94f},
                               radius * 0.14f, Fade(BLACK, 0.4f));
                }
            } else if (appearance.surface == SurfaceStyle::Rocky ||
                       appearance.surface == SurfaceStyle::Irregular) {
                DrawSphereWires(position, radius * 1.005f, 7, 9, Fade(BLACK, 0.18f));
            }
        }
    }
}

void Renderer::drawBodyLabels(const Simulation& simulation) const {
    for (std::size_t i = 0; i < simulation.bodyCount(); ++i) {
        const CelestialBody& body = simulation.body(i);
        Vector2 position;
        if (!project(body.position(), position)) continue;
        float radius = bodyScreenRadius(body);
        if (simulation.dimension() == 3 && radius > 5.0f && radius < 2000.0f) {
            Color color = toColor(body.appearance().color);
            DrawCircleGradient(static_cast<int>(position.x - radius * 0.28f),
                               static_cast<int>(position.y - radius * 0.28f),
                               radius * 0.75f, Fade(WHITE, 0.24f), Fade(color, 0.0f));
        }
        std::string label = std::to_string(i + 1) + " " + body.name();
        if (body.name().empty()) label = std::to_string(i + 1) + " " + bodyDisplayName(body);
        Theme::drawText(label.c_str(), static_cast<int>(position.x + radius + 6),
                        static_cast<int>(position.y - 7), 16, Theme::text);
    }
}

void Renderer::drawScreenArrow(Vector2 start, Vector2 end, Color color) const {
    float dx = end.x - start.x;
    float dy = end.y - start.y;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length < 3.0f) return;
    DrawLineEx(start, end, 3.0f, color);
    Vector2 left = {end.x - dx / length * 13.0f - dy / length * 6.0f,
                    end.y - dy / length * 13.0f + dx / length * 6.0f};
    Vector2 right = {end.x - dx / length * 13.0f + dy / length * 6.0f,
                     end.y - dy / length * 13.0f - dx / length * 6.0f};
    DrawTriangle(end, left, right, color);
}

void Renderer::drawLaunchVectors(const Simulation& simulation,
                                 const std::vector<VectorND>* velocities) const {
    if (velocities == nullptr) return;
    std::size_t count = std::min(simulation.bodyCount(), velocities->size());
    for (std::size_t i = 0; i < count; ++i) {
        const CelestialBody& body = simulation.body(i);
        const VectorND& velocity = (*velocities)[i];
        if (velocity.dimension() != simulation.dimension() || velocity.norm() < 0.000001) continue;
        Vector2 start;
        Vector2 end;
        if (!project(body.position(), start) ||
            !project(body.position() + velocity * 10.0, end)) continue;
        DrawCircleLinesV(start, 8.0f, Theme::active);
        drawScreenArrow(start, end, Theme::active);
    }
}

void Renderer::drawPlacementPreview(const VectorND* position, Vector2 dragEnd,
                                    std::size_t dimension, double placementDistance,
                                    bool placementPlane) const {
    if (position == nullptr) return;
    Vector2 start;
    if (!project(*position, start)) return;
    DrawCircleV(start, 11, Fade(Theme::active, 0.18f));
    DrawCircleLinesV(start, 8, Theme::active);
    float dx = dragEnd.x - start.x;
    float dy = dragEnd.y - start.y;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length < 3.0f) {
        Theme::drawText("Отпустите: без скорости", static_cast<int>(start.x + 14),
                        static_cast<int>(start.y - 20), 15, Theme::text);
        return;
    }
    DrawLineEx(start, dragEnd, 1.5f, Fade(Theme::active, 0.35f));
    VectorND velocity = velocityFromDrag(static_cast<int>(start.x),
                                          static_cast<int>(start.y),
                                          static_cast<int>(dragEnd.x),
                                          static_cast<int>(dragEnd.y),
                                          dimension, placementDistance, placementPlane);
    Vector2 arrowEnd = {start.x - dx, start.y - dy};
    Vector2 projectedEnd;
    if (project(*position + velocity * 10.0, projectedEnd)) arrowEnd = projectedEnd;
    drawScreenArrow(start, arrowEnd, Theme::active);
    std::string speed = "Скорость: " + readableNumber(DisplayUnits::speedValue(velocity.norm(), ViewSettings::kilometersPerHour())) +
                        " " + (ViewSettings::kilometersPerHour() ? "км/ч" : "м/с");
    Theme::drawText(speed.c_str(),
                    static_cast<int>(arrowEnd.x + 12), static_cast<int>(arrowEnd.y - 20),
                    15, Theme::text);
}

void Renderer::drawGroups(int selectedKind, bool observerMode) const {
    int bottom = GetScreenHeight() - paletteHeight;
    Theme::surface(0, topHeight, groupWidth, bottom - topHeight);
    DrawLine(groupWidth - 1, topHeight, groupWidth - 1, bottom, Theme::border);
    Theme::eyeMark(groupWidth - 28, topHeight + 25, 10.0f, Theme::accent);
    Theme::drawText("НЕБЕСНЫЕ ТЕЛА", 16, topHeight + 16, 14, Theme::muted);
    BeginScissorMode(0, topHeight + 42, groupWidth, bottom - topHeight - 42);
    int top = topHeight + 48 - catalogScroll_;
    for (int group = 0; group < bodyGroupCount(); ++group) {
        Rectangle bounds = {10.0f, static_cast<float>(top), static_cast<float>(groupWidth - 20), 38.0f};
        if (top + 38 >= topHeight + 42 && top < bottom) {
            Theme::button(bounds, expandedGroups_[group] && !observerMode, !observerMode);
            int size = 14;
            while (size > 11 && Theme::textWidth(bodyGroupName(group), size) > groupWidth - 48) --size;
            Theme::drawText(expandedGroups_[group] ? "-" : "+", 18, top + 8, 18, Theme::accent);
            Theme::drawText(bodyGroupName(group), 37, top + (38 - size) / 2, size, Theme::text);
        }
        top += 44;
        if (!expandedGroups_[group]) continue;
        for (int slot = 0; slot < bodyCountInGroup(group); ++slot) {
            int kind = bodyTypeInGroup(group, slot);
            if (top + 30 >= topHeight + 42 && top < bottom) {
                Rectangle item = {22.0f, static_cast<float>(top), static_cast<float>(groupWidth - 32), 30.0f};
                Theme::button(item, kind == selectedKind && !observerMode, !observerMode);
                DrawCircle(34, top + 15, 5, toColor(bodyOption(kind).color));
                int size = 13;
                while (size > 10 && Theme::textWidth(bodyOption(kind).name, size) > groupWidth - 62) --size;
                Theme::drawText(bodyOption(kind).name, 46, top + (30 - size) / 2, size, Theme::text);
            }
            top += 34;
        }
    }
    EndScissorMode();
    if (catalogMaxScroll() > 0) {
        float track = static_cast<float>(bottom - topHeight - 52);
        float viewport = static_cast<float>(bottom - topHeight);
        float thumb = std::max(28.0f, track * viewport / catalogContentHeight());
        float offset = (track - thumb) * catalogScroll_ / catalogMaxScroll();
        DrawRectangle(groupWidth - 5, topHeight + 46 + static_cast<int>(offset),
                      2, static_cast<int>(thumb), Theme::border);
    }
}

void Renderer::drawControls(double timeScale, const char* methodName,
                            std::size_t dimension, bool placementPlane,
                            bool observerMode) const {
    int sceneWidth = GetScreenWidth() - panelWidth;
    int top = GetScreenHeight() - paletteHeight;
    Theme::surface(groupWidth, top, sceneWidth - groupWidth, paletteHeight);
    DrawLine(groupWidth, top, sceneWidth, top, Theme::border);
    Theme::drawText("СКОРОСТЬ ВРЕМЕНИ", groupWidth + 16, top + 12, 16, Theme::muted);
    std::string speed = readableNumber(timeScale) + "x";
    Theme::drawText(speed.c_str(), sceneWidth - 24 - Theme::textWidth(speed.c_str(), 17),
                    top + 12, 17, Theme::text);
    int left = groupWidth + 32;
    int right = sceneWidth - 32;
    int railY = top + 61;
    DrawLineEx({static_cast<float>(left), static_cast<float>(railY)},
               {static_cast<float>(right), static_cast<float>(railY)}, 5.0f, Theme::border);
    float fraction = std::clamp(static_cast<float>((timeScale - 0.1) / 3.9), 0.0f, 1.0f);
    int thumbX = left + static_cast<int>((right - left) * fraction);
    DrawLineEx({static_cast<float>(left), static_cast<float>(railY)},
               {static_cast<float>(thumbX), static_cast<float>(railY)}, 5.0f, Theme::accent);
    DrawCircle(thumbX, railY, 11, observerMode ? Theme::muted : Theme::active);
    DrawCircleLines(thumbX, railY, 13, Fade(Theme::active, 0.35f));
    int width = sceneWidth - groupWidth - 32;
    int count = dimension == 3 ? 4 : 3;
    int cell = (width - (count - 1) * 8) / count;
    const char* labels[] = {"ЭЙЛЕР", "РУНГЕ-КУТТА", "ВЕРЛЕ"};
    const char* names[] = {"Эйлер", "Рунге-Кутта", "Верле"};
    for (int index = 0; index < 3; ++index) {
        Rectangle button = {static_cast<float>(groupWidth + 16 + index * (cell + 8)),
                            static_cast<float>(top + 90), static_cast<float>(cell), 40.0f};
        Theme::button(button, std::string(methodName) == names[index], !observerMode);
        Theme::centeredText(labels[index], button, 15, Theme::text);
    }
    if (dimension == 3) {
        Rectangle button = {static_cast<float>(groupWidth + 16 + 3 * (cell + 8)),
                            static_cast<float>(top + 90), static_cast<float>(cell), 40.0f};
        Theme::button(button, placementPlane, !observerMode);
        Theme::centeredText(placementPlane ? "СЕЧЕНИЕ: ВКЛ" : "СЕЧЕНИЕ: ВЫКЛ",
                            button, 14, Theme::text);
    }
    Theme::drawText(observerMode ? "ПКМ: редактор" : "ЛКМ: запуск тела  |  ПКМ: наблюдатель",
                    groupWidth + 16, top + 132, 13, Theme::muted);
}

void Renderer::drawObjectPanel(const Simulation& simulation, int selectedBody,
                               const char* massInput, bool editingMass,
                               bool observerMode,
                               const IntegrationReadout* readout) const {
    int left = GetScreenWidth() - panelWidth;
    int x = left + 18;
    Theme::surface(left, topHeight, panelWidth, GetScreenHeight() - topHeight);
    DrawLine(left, topHeight, left, GetScreenHeight(), Theme::border);
    Theme::drawText("СВОЙСТВА ОБЪЕКТА", x, topHeight + 18, 19, Theme::text);
    if (selectedBody < 0 || static_cast<std::size_t>(selectedBody) >= simulation.bodyCount()) {
        Theme::drawText(observerMode ? "Наблюдайте за телами" : "Выберите тело на сцене",
                        x, topHeight + 75, 17, Theme::muted);
        if (!observerMode) {
            Theme::drawText("Нажмите на планету или звезду",
                            x, topHeight + 106, 15, Theme::muted);
        }
        Theme::drawText(TextFormat("%s: %i", "Тел",
                                   static_cast<int>(simulation.bodyCount())),
                        x, topHeight + 157, 17, Theme::accent);
        return;
    }
    const CelestialBody& body = simulation.body(selectedBody);
    Color color = toColor(body.appearance().color);
    DrawCircle(x + 16, topHeight + 67, 16, color);
    Theme::drawText(bodyDisplayName(body), x + 44, topHeight + 56, 19, Theme::text);
    Theme::drawText(TextFormat("Тело %i", selectedBody + 1), x, topHeight + 94,
                    15, Theme::muted);
    std::string mass = "Масса: " +
                       readableNumber(body.mass() * DisplayUnits::tonnesPerMassUnit) + " т";
    Theme::drawText(mass.c_str(),
                    x, topHeight + 120, 17, Theme::text);
    std::string speed = "Скорость: " +
                        readableNumber(DisplayUnits::speedValue(body.velocity().norm(), ViewSettings::kilometersPerHour())) +
                        " " + (ViewSettings::kilometersPerHour() ? "км/ч" : "м/с");
    Theme::drawText(speed.c_str(), x, topHeight + 148, 16, Theme::muted);
    if (observerMode) {
        Theme::drawText("ТОЛЬКО ПРОСМОТР", x, topHeight + 197, 15, Theme::accent);
    } else {
        Theme::drawText("НОВАЯ МАССА, т", x,
                        topHeight + 177, 14, Theme::accent);
        Rectangle field = {static_cast<float>(x), static_cast<float>(topHeight + 197),
                           static_cast<float>(panelWidth - 36), 36};
        DrawRectangleRounded(field, 0.18f, 8, Theme::panelAlt);
        DrawRectangleRoundedLinesEx(field, 0.18f, 8, 1,
                                    editingMass ? Theme::active : Theme::border);
        BeginScissorMode(x + 10, topHeight + 200, panelWidth - 56, 30);
        Theme::drawText(massInput[0] == '\0' ? "Например: 1,5 млн" : massInput,
                        x + 12, topHeight + 205, 17,
                        massInput[0] == '\0' ? Theme::muted : Theme::text);
        EndScissorMode();
        Rectangle apply = {static_cast<float>(x), static_cast<float>(topHeight + 241), 160, 34};
        Rectangle remove = {static_cast<float>(x + 172), static_cast<float>(topHeight + 241), 162, 34};
        Theme::button(apply, false, true);
        Theme::button(remove, false, true);
        Theme::centeredText("ПРИМЕНИТЬ", apply, 15, Theme::text);
        Theme::centeredText("УДАЛИТЬ", remove, 15, Theme::text);
    }
    std::string radius = "Радиус на сцене: " + readableNumber(body.appearance().radius);
    Theme::drawText(radius.c_str(),
                    x, topHeight + 286, 14, Theme::muted);
    DrawLine(x, topHeight + 315, GetScreenWidth() - 18, topHeight + 315, Theme::border);
    Theme::drawText("ПОЛОЖЕНИЕ, ед. сцены", x, topHeight + 326,
                    14, Theme::accent);
    for (std::size_t axis = 0; axis < body.position().dimension(); ++axis) {
        std::string coordinate = std::string(1, "XYZ"[axis]) + "   " +
                                 readableNumber(body.position()[axis]);
        Theme::drawText(coordinate.c_str(),
                        x, topHeight + 352 + static_cast<int>(axis) * 24, 16, Theme::text);
    }
    int velocityY = topHeight + 360 + static_cast<int>(body.position().dimension()) * 24;
    Theme::drawText(TextFormat("СКОРОСТЬ, %s", (ViewSettings::kilometersPerHour() ? "км/ч" : "м/с")), x, velocityY,
                    14, Theme::accent);
    for (std::size_t axis = 0; axis < body.velocity().dimension(); ++axis) {
        std::string component = std::string(1, "XYZ"[axis]) + "   " +
                                readableNumber(DisplayUnits::speedValue(body.velocity()[axis], ViewSettings::kilometersPerHour()));
        Theme::drawText(component.c_str(),
                        x, velocityY + 26 + static_cast<int>(axis) * 24, 16, Theme::text);
    }
    int changeY = velocityY + 34 + static_cast<int>(body.velocity().dimension()) * 24;
    DrawLine(x, changeY - 5, GetScreenWidth() - 18, changeY - 5, Theme::border);
    if (readout != nullptr && readout->valid) {
        std::string period = "ИЗМЕНЕНИЯ ЗА " + readableNumber(readout->interval) + " ед. времени";
        Theme::drawText(period.c_str(), x, changeY + 4, 14, Theme::accent);
        std::string moved = "Смещение: " + readableNumber(readout->displacement) + " ед. сцены";
        std::string delta = "Изм. скорости: " +
            readableNumber(DisplayUnits::speedValue(readout->speedChange, ViewSettings::kilometersPerHour())) +
            (ViewSettings::kilometersPerHour() ? " км/ч" : " м/с");
        std::string acceleration = "Ускорение: " +
            readableNumber(DisplayUnits::speedValue(readout->acceleration, ViewSettings::kilometersPerHour())) +
            (ViewSettings::kilometersPerHour() ? " км/ч" : " м/с") + " / ед.";
        Theme::drawText(moved.c_str(), x, changeY + 28, 15, Theme::text);
        Theme::drawText(delta.c_str(), x, changeY + 51, 15, Theme::text);
        Theme::drawText(acceleration.c_str(), x, changeY + 74, 15, Theme::text);
    } else {
        Theme::drawText("ИЗМЕНЕНИЯ ПАРАМЕТРОВ", x, changeY + 4, 14, Theme::accent);
        Theme::drawText("Ожидание расчёта...", x, changeY + 28, 15, Theme::muted);
    }
}

void Renderer::drawLeftFooter(bool paused, bool observerMode) const {
    int top = GetScreenHeight() - paletteHeight;
    Theme::surface(0, top, groupWidth, paletteHeight);
    Theme::drawText("СИМУЛЯЦИЯ", 16, top + 13, 14, Theme::muted);
    Rectangle pause = {10, static_cast<float>(top + 40), groupWidth - 20.0f, 42};
    Rectangle reset = {10, static_cast<float>(top + 92), groupWidth - 20.0f, 42};
    Theme::button(pause, false, !observerMode);
    Theme::button(reset, false, !observerMode);
    Theme::centeredText(paused ? "ПРОДОЛЖИТЬ"
                              : "ПАУЗА",
                        pause, 17, Theme::text);
    Theme::centeredText("СБРОС", reset, 17, Theme::text);
}

void Renderer::drawInfo(const Simulation& simulation, const char* methodName,
                        bool paused, double placementDistance, bool placementPlane,
                        bool observerMode,
                        const char* message) const {
    int width = GetScreenWidth();
    Theme::surface(0, 0, width, topHeight);
    DrawLine(0, topHeight - 1, width, topHeight - 1, Theme::border);
    std::string status = std::to_string(simulation.dimension()) + "D   ВРЕМЯ " +
                         readableNumber(simulation.time()) + " ед.   ЭНЕРГИЯ " +
                         readableNumber(simulation.totalEnergy()) + " усл. ед.   " +
                         methodName + "   " + (paused ? "ПАУЗА" : "РАБОТАЕТ") +
                         (observerMode ? "   НАБЛЮДАТЕЛЬ" : "   РЕДАКТОР");
    BeginScissorMode(0, 0, width - 245, topHeight);
    Theme::drawText(status.c_str(), 16, 10, 18, Theme::text);
    Theme::drawText(observerMode ? "ПКМ или Esc: вернуться в редактор" :
                    "P пауза | R сброс | 1 Эйлер | 2 Рунге-Кутта | 3 Верле",
             16, 37, 14, Theme::muted);
    if (simulation.dimension() == 3 && !placementPlane) {
        std::string level = "ГЛУБИНА: " + readableNumber(placementDistance) + " ед.";
        Theme::drawText(level.c_str(), width - panelWidth - 95, 37, 15, Theme::accent);
    }
    EndScissorMode();
    Rectangle menuButton = {static_cast<float>(width - 230), 12, 108, 39};
    Rectangle exitButton = {static_cast<float>(width - 112), 12, 100, 39};
    Theme::button(menuButton, false, true);
    Theme::button(exitButton, false, true);
    Theme::centeredText("МЕНЮ", menuButton, 17, Theme::text);
    Theme::centeredText("ВЫХОД", exitButton, 17, Theme::text);
    if (message != nullptr && message[0] != '\0') {
        Theme::drawText(message, groupWidth + 16, topHeight + 12, 17, Theme::active);
    }
}

void Renderer::draw(const Simulation& simulation, const char* methodName,
                    bool paused, int selectedKind,
                    double placementDistance, bool placementPlane,
                    bool observerMode, const char* message,
                    const VectorND* pendingPosition, Vector2 dragEnd,
                    int selectedBody, const char* massInput, bool editingMass,
                    const std::vector<VectorND>* launchVelocities,
                    double timeScale, const IntegrationReadout* readout) const {
    BeginDrawing();
    ClearBackground(Theme::background);
    DrawRectangleGradientV(groupWidth, topHeight,
                           GetScreenWidth() - panelWidth - groupWidth,
                           GetScreenHeight() - topHeight - paletteHeight,
                           {22, 7, 12, 255}, {4, 3, 5, 255});
    int sceneWidth = GetScreenWidth() - panelWidth - groupWidth;
    int sceneHeight = GetScreenHeight() - topHeight - paletteHeight;
    BeginScissorMode(groupWidth, topHeight, sceneWidth, sceneHeight);
    float glow = 0.88f + 0.12f * sinf(static_cast<float>(GetTime()) * 0.55f);
    DrawCircleGradient(groupWidth + sceneWidth / 4, topHeight + sceneHeight / 3,
                       260, {105, 10, 25, static_cast<unsigned char>(42 * glow)}, {105, 10, 25, 0});
    DrawCircleGradient(groupWidth + sceneWidth * 3 / 4, topHeight + sceneHeight * 2 / 3,
                       210, {67, 5, 15, static_cast<unsigned char>(32 * glow)}, {67, 5, 15, 0});
    for (int i = 0; i < 180; ++i) {
        int x = groupWidth + ((i * 193 + 37) % sceneWidth);
        int y = topHeight + ((i * 137 + 53 + i * i * 7) % sceneHeight);
        float size = (i % 17 == 0) ? 2.0f : 1.0f;
        Color star = (i % 5 == 0) ? Color{255, 91, 104, 190}
                                  : Color{215, 160, 164, 105};
        DrawCircle(x, y, size, star);
        if (i % 29 == 0) DrawCircleGradient(x, y, 9, Fade(star, 0.18f), Fade(star, 0));
        if (i % 47 == 0) {
            DrawLine(x - 3, y, x + 3, y, Fade(Theme::accent, 0.34f));
            DrawLine(x, y - 3, x, y + 3, Fade(Theme::accent, 0.34f));
        }
    }
    if (simulation.dimension() == 2) BeginMode2D(camera2D());
    else BeginMode3D(camera3D());
    drawBackground(simulation.dimension(), placementPlane);
    drawTrails(simulation.dimension());
    drawBodies(simulation);
    if (simulation.dimension() == 2) EndMode2D();
    else EndMode3D();
    drawBodyLabels(simulation);
    if (paused) drawLaunchVectors(simulation, launchVelocities);
    if (selectedBody >= 0 && static_cast<std::size_t>(selectedBody) < simulation.bodyCount()) {
        Vector2 screen;
        if (project(simulation.body(selectedBody).position(), screen)) {
            float radius = bodyScreenRadius(simulation.body(selectedBody));
            if (radius < 12.0f) radius = 12.0f;
            DrawCircleLinesV(screen, radius + 7.0f, Theme::active);
        }
    }
    if (!observerMode) {
        drawPlacementPreview(pendingPosition, dragEnd, simulation.dimension(),
                             placementDistance, placementPlane);
    }
    VectorND axis(simulation.dimension());
    Vector2 screen;
    axis[0] = 18;
    if (project(axis, screen)) Theme::drawText("X", static_cast<int>(screen.x), static_cast<int>(screen.y), 17, Theme::accent);
    axis[0] = 0;
    axis[1] = 18;
    if (project(axis, screen)) Theme::drawText("Y", static_cast<int>(screen.x), static_cast<int>(screen.y), 17, Theme::muted);
    if (simulation.dimension() == 3) {
        axis[1] = 0;
        axis[2] = 12;
        if (project(axis, screen)) Theme::drawText("Z", static_cast<int>(screen.x), static_cast<int>(screen.y), 17, Theme::text);
    }
    EndScissorMode();
    if (observerMode && simulation.dimension() == 3) {
        int centerX = GetScreenWidth() / 2;
        int centerY = GetScreenHeight() / 2;
        DrawLine(centerX - 7, centerY, centerX - 2, centerY, Theme::muted);
        DrawLine(centerX + 2, centerY, centerX + 7, centerY, Theme::muted);
        DrawLine(centerX, centerY - 7, centerX, centerY - 2, Theme::muted);
        DrawLine(centerX, centerY + 2, centerX, centerY + 7, Theme::muted);
    }
    drawGroups(selectedKind, observerMode);
    drawLeftFooter(paused, observerMode);
    drawControls(timeScale, methodName, simulation.dimension(), placementPlane, observerMode);
    drawObjectPanel(simulation, selectedBody, massInput, editingMass, observerMode, readout);
    drawInfo(simulation, methodName, paused, placementDistance,
             placementPlane, observerMode, message);
    EndDrawing();
}
