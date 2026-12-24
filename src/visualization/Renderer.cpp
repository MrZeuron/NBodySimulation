#include "Renderer.h"
#include "Theme.h"
#include "NumberFormat.h"
#include "ViewSettings.h"
#include "../domain/BodyCatalog.h"
#include "../lab/Laboratory.h"
#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

static void drawCircleGradient(Vector2 p, float r, Color inner, Color outer) {
#if RAYLIB_VERSION_MAJOR >= 6
    DrawCircleGradient(p, r, inner, outer);
#else
    DrawCircleGradient(static_cast<int>(p.x), static_cast<int>(p.y), r, inner, outer);
#endif
}

static const char* bodyDisplayName(const CelestialBody& b) {
    int k = bodyTypeOf(b, -1);
    return k < 0 ? "Тело" : bodyOption(k).n;
}

static Color toColor(BodyColor col, unsigned char alpha = 255) {
    return {static_cast<unsigned char>(col.cr),
            static_cast<unsigned char>(col.cg),
            static_cast<unsigned char>(col.cb), alpha};
}

Renderer::Renderer() : sc(1.0), c2{0, 0},
                       eg(bodyGroupCount(), false) {
}

void Renderer::setScale(double scale) {
    if (!std::isfinite(scale) || scale < 0.1 || scale > 5.0) {
        throw std::invalid_argument("View scale must be between 0.1 and 5");
    }
    sc = scale;
}

double Renderer::scale() const {
    return sc;
}

void Renderer::resetCamera() {
    sc = 1.0;
    c2 = {0, 0};
}

void Renderer::focusScene(const Simulation& sim) {
    if (sim.bodyCount() == 0) { resetCamera(); return; }
    double minX = sim.body(0).position()[0];
    double maxX = minX;
    double minY = sim.body(0).position()[1];
    double maxY = minY;
    for (std::size_t ix = 1; ix < sim.bodyCount(); ++ix) {
        const VectorND& p = sim.body(ix).position();
        minX = std::min(minX, p[0]); maxX = std::max(maxX, p[0]);
        minY = std::min(minY, p[1]); maxY = std::max(maxY, p[1]);
    }
    c2 = {static_cast<float>((minX + maxX) / 2.0),
          static_cast<float>((minY + maxY) / 2.0)};
    double sceneWidth = GetScreenWidth() - GROUP_W - PANEL_W;
    double sceneHeight = GetScreenHeight() - TOP_H - PALETTE_H;
    double widthScale = sceneWidth / (22.0 * std::max(12.0, (maxX - minX) * 1.35));
    double heightScale = sceneHeight / (22.0 * std::max(9.0, (maxY - minY) * 1.35));
    sc = std::clamp(std::min(widthScale, heightScale), 0.1, 5.0);
}

void Renderer::moveCamera(double fw, double rt, double s, double sm) {
    if (s <= 0 || !std::isfinite(s)) return;
    if (s > 0.1) s = 0.1;
    if (!std::isfinite(sm) || sm <= 0.0) return;
    double l = std::sqrt(fw * fw + rt * rt);
    if (l == 0) return;
    fw /= l;
    rt /= l;
    double ds = 10.0 * s * sm / sc;
    c2.x += static_cast<float>(rt * ds);
    c2.y -= static_cast<float>(fw * ds);
}

void Renderer::clearTrails() {
    tr.clear();
    trailFrame = 0;
    trailStride = 1;
}

void Renderer::record(const Simulation& sim) {
    if (trailFrame++ % trailStride != 0) return;
    tr.resize(sim.bodyCount());
    std::size_t limit = std::min<std::size_t>(8192, 65536 / std::max<std::size_t>(1, tr.size()));
    bool compact = false;
    for (std::size_t i = 0; i < tr.size(); ++i) {
        if (tr[i].empty() || (tr[i].back() - sim.body(i).position()).squaredNorm() > 1e-18) {
            tr[i].push_back(sim.body(i).position());
        }
        compact = compact || tr[i].size() >= limit;
    }
    if (compact) {
        for (auto& points : tr) {
            if (points.size() < 2) continue;
            for (std::size_t ix = 0; ix < points.size() / 2; ++ix) points[ix] = points[ix * 2];
            points.erase(points.begin() + points.size() / 2, points.end());
        }
        trailStride *= 2;
    }
}

Camera2D Renderer::camera2D() const {
    Camera2D camera = {};
    camera.target = c2;
    camera.offset = {(GROUP_W + GetScreenWidth() - PANEL_W) / 2.0f,
                     (TOP_H + GetScreenHeight() - PALETTE_H) / 2.0f};
    camera.rotation = 0;
    camera.zoom = static_cast<float>(22.0 * sc);
    return camera;
}

bool Renderer::project(const VectorND& p, Vector2& screen) const {
    screen = GetWorldToScreen2D({static_cast<float>(p[0]),
                                 static_cast<float>(p[1])}, camera2D());
    return std::isfinite(screen.x) && std::isfinite(screen.y) &&
           std::abs(screen.x) < 100000.0f && std::abs(screen.y) < 100000.0f;
}

float Renderer::bodyScreenRadius(const CelestialBody& b) const {
    float r = static_cast<float>(b.appearance().r * 22.0 * sc);
    if (r < 4.0f) r = 4.0f;
    return r;
}

bool Renderer::screenToWorld(int x, int y, VectorND& p) const {
    int sceneWidth = GetScreenWidth() - PANEL_W;
    int sceneBottom = GetScreenHeight() - PALETTE_H;
    if (x < GROUP_W || x >= sceneWidth || y < TOP_H || y >= sceneBottom) {
        return false;
    }
    p = VectorND::zero2();
    Vector2 world = GetScreenToWorld2D({static_cast<float>(x),
                                         static_cast<float>(y)}, camera2D());
    p[0] = world.x;
    p[1] = world.y;
    for (std::size_t ax = 0; ax < 2; ++ax) {
        if (!std::isfinite(p[ax])) return false;
    }
    return true;
}

VectorND Renderer::velocityFromDrag(int startX, int startY, int endX, int endY) const {
    VectorND v = VectorND::zero2();
    Vector2 first = GetScreenToWorld2D({static_cast<float>(startX),
                                         static_cast<float>(startY)}, camera2D());
    Vector2 last = GetScreenToWorld2D({static_cast<float>(endX),
                                        static_cast<float>(endY)}, camera2D());
    v[0] = (first.x - last.x) * 0.1;
    v[1] = (first.y - last.y) * 0.1;
    return v;
}

int Renderer::catalogcontentHeight() const {
    int height = 48 + bodyGroupCount() * 44 + 8;
    for (int g = 0; g < bodyGroupCount(); ++g) {
        if (eg[g]) height += bodyCountInGroup(g) * 34;
    }
    return height;
}

int Renderer::catalogMaxScroll() const {
    int viewport = GetScreenHeight() - PALETTE_H - TOP_H;
    return std::max(0, catalogcontentHeight() - viewport);
}

void Renderer::toggleGroup(int g) {
    if (g < 0 || g >= bodyGroupCount()) return;
    eg[g] = !eg[g];
    cs = std::min(cs, catalogMaxScroll());
}

void Renderer::scrollObjectPanel(float wheel) {
    int viewport = GetScreenHeight() - TOP_H - 52;
    ps = std::clamp(ps - static_cast<int>(wheel * 48), 0, std::max(0, ph - viewport));
}

void Renderer::scrollGroups(float wheel) {
    cs = std::clamp(cs - static_cast<int>(wheel * 48),
                                0, catalogMaxScroll());
}

int Renderer::groupAt(int x, int y) const {
    int bottom = GetScreenHeight() - PALETTE_H;
    if (x < 0 || x >= GROUP_W || y < TOP_H + 42 || y >= bottom) return -1;
    int top = TOP_H + 48 - cs;
    for (int g = 0; g < bodyGroupCount(); ++g) {
        if (y >= top && y < top + 38) return g;
        top += 44;
        if (eg[g]) top += bodyCountInGroup(g) * 34;
    }
    return -1;
}

int Renderer::bodyItemAt(int x, int y) const {
    int bottom = GetScreenHeight() - PALETTE_H;
    if (x < 0 || x >= GROUP_W || y < TOP_H + 42 || y >= bottom) return -1;
    int top = TOP_H + 48 - cs;
    for (int g = 0; g < bodyGroupCount(); ++g) {
        top += 44;
        if (!eg[g]) continue;
        for (int sl = 0; sl < bodyCountInGroup(g); ++sl) {
            if (y >= top && y < top + 30) return bodyTypeInGroup(g, sl);
            top += 34;
        }
    }
    return -1;
}

bool Renderer::timeScaleAt(int x, int y, double& fraction) const {
    int left = GROUP_W + 32;
    int rt = GetScreenWidth() - PANEL_W - 32;
    int top = GetScreenHeight() - PALETTE_H;
    if (x < left - 12 || x > rt + 12 || y < top + 38 || y > top + 82) return false;
    fraction = std::clamp(static_cast<double>(x - left) / (rt - left), 0.0, 1.0);
    return true;
}

int Renderer::integratorAt(int x, int y) const {
    int top = GetScreenHeight() - PALETTE_H + 90;
    if (y < top || y >= top + 40) return -1;
    int left = GROUP_W + 16;
    int width = GetScreenWidth() - PANEL_W - GROUP_W - 32;
    int count = 3;
    int cell = (width - (count - 1) * 8) / count;
    for (int ix = 0; ix < 3; ++ix) {
        int bx = left + ix * (cell + 8);
        if (x >= bx && x < bx + cell) return ix;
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

bool Renderer::saveButtonAt(int x, int y) const {
    return x >= GetScreenWidth() - 370 && x < GetScreenWidth() - 240 &&
           y >= 12 && y < 51;
}

bool Renderer::pauseButtonAt(int x, int y) const {
    return x >= 10 && x < GROUP_W - 10 &&
           y >= GetScreenHeight() - PALETTE_H + 40 &&
           y < GetScreenHeight() - PALETTE_H + 82;
}

bool Renderer::resetButtonAt(int x, int y) const {
    return x >= 10 && x < GROUP_W - 10 &&
           y >= GetScreenHeight() - PALETTE_H + 92 &&
           y < GetScreenHeight() - PALETTE_H + 134;
}

bool Renderer::massFieldAt(int x, int y) const {
    if (y < TOP_H + 52 || y >= GetScreenHeight()) return false;
    y += ps;
    return x >= GetScreenWidth() - PANEL_W + 18 && x < GetScreenWidth() - 18 &&
           y >= TOP_H + 197 && y < TOP_H + 233;
}

bool Renderer::applyMassAt(int x, int y) const {
    if (y < TOP_H + 52 || y >= GetScreenHeight()) return false;
    y += ps;
    return x >= GetScreenWidth() - PANEL_W + 18 &&
           x < GetScreenWidth() - PANEL_W + 178 &&
           y >= TOP_H + 241 && y < TOP_H + 275;
}

bool Renderer::deleteBodyAt(int x, int y) const {
    if (y < TOP_H + 52 || y >= GetScreenHeight()) return false;
    y += ps;
    return x >= GetScreenWidth() - PANEL_W + 190 && x < GetScreenWidth() - 18 &&
           y >= TOP_H + 241 && y < TOP_H + 275;
}

int Renderer::bodyAt(int x, int y, const Simulation& sim) const {
    if (x < GROUP_W || x >= GetScreenWidth() - PANEL_W ||
        y < TOP_H || y >= GetScreenHeight() - PALETTE_H) return -1;
    int found = -1;
    float best = 1000000.0f;
    for (std::size_t i = 0; i < sim.bodyCount(); ++i) {
        Vector2 screen;
        if (!project(sim.body(i).position(), screen)) continue;
        float r = bodyScreenRadius(sim.body(i));
        if (r < 10.0f) r = 10.0f;
        float dx = screen.x - x;
        float dy = screen.y - y;
        float ds = std::sqrt(dx * dx + dy * dy);
        if (ds <= r + 5.0f && ds < best) {
            found = static_cast<int>(i);
            best = ds;
        }
    }
    return found;
}

void Renderer::drawBackground() const {
        if (!ViewSettings::grid2D()) return;
        Camera2D camera = camera2D();
        float targetPixels = sc < 1.0 ? 80.0f + 50.0f * (1.0f - sc) : 80.0f;
        float step = 1.0f;
        while (step * camera.zoom < targetPixels) step *= 2.0f;
        Vector2 a = GetScreenToWorld2D({static_cast<float>(GROUP_W),
                                         static_cast<float>(TOP_H)}, camera);
        Vector2 b = GetScreenToWorld2D({static_cast<float>(GetScreenWidth() - PANEL_W),
                                         static_cast<float>(GetScreenHeight() - PALETTE_H)}, camera);
        float left = std::min(a.x, b.x);
        float rt = std::max(a.x, b.x);
        float top = std::min(a.y, b.y);
        float bottom = std::max(a.y, b.y);
        for (float x = std::floor(left / step) * step; x <= rt; x += step) {
            DrawLineEx({x, top}, {x, bottom}, 1.0f / camera.zoom,
                       std::abs(x) < step * 0.1f ? Theme::accent : Theme::grid);
        }
        for (float y = std::floor(top / step) * step; y <= bottom; y += step) {
            DrawLineEx({left, y}, {rt, y}, 1.0f / camera.zoom,
                       std::abs(y) < step * 0.1f ? Theme::muted : Theme::grid);
        }
}

void Renderer::drawTrails() const {
    if (!ViewSettings::trails()) return;
    for (std::size_t i = 0; i < tr.size(); ++i) {
        for (std::size_t j = 1; j < tr[i].size(); ++j) {
            DrawLineEx({static_cast<float>(tr[i][j - 1][0]),
                        static_cast<float>(tr[i][j - 1][1])},
                       {static_cast<float>(tr[i][j][0]),
                        static_cast<float>(tr[i][j][1])},
                       1.8f / camera2D().zoom, {190, 74, 89, 215});
        }
    }
}

void Renderer::drawBodies(const Simulation& sim) const {
    for (std::size_t i = 0; i < sim.bodyCount(); ++i) {
        const CelestialBody& b = sim.body(i);
        Appearance appearance = b.appearance();
        Color col = toColor(appearance.col);
        float r = static_cast<float>(appearance.r);
        float minimum = static_cast<float>(4.0 / (22.0 * sc));
        if (r < minimum) r = minimum;
            Vector2 p = {static_cast<float>(b.position()[0]),
                                static_cast<float>(b.position()[1])};
            if (ViewSettings::effects() && appearance.gl > 0.0) {
                DrawCircleV(p, r * 1.9f, Fade(col, 0.05f));
                DrawCircleV(p, r * 1.45f, Fade(col, 0.12f));
            }
            if (appearance.surface == SurfaceStyle::Irregular) {
                DrawPoly(p, 7, r, 12.0f, col);
                DrawPolyLinesEx(p, 7, r, 12.0f, 0.06f * r, Fade(WHITE, 0.18f));
            } else {
                DrawCircleV(p, r, col);
            }
            if (appearance.surface != SurfaceStyle::Dark &&
                appearance.surface != SurfaceStyle::Irregular) {
                DrawCircleV({p.x + r * 0.16f, p.y + r * 0.16f},
                            r * 0.78f, Fade(BLACK, 0.18f));
                DrawCircleV({p.x - r * 0.28f, p.y - r * 0.3f},
                            r * 0.36f, Fade(WHITE, 0.25f));
            }
            if (appearance.surface == SurfaceStyle::Dark) {
                DrawCircleV(p, r * 0.70f, Theme::background);
                DrawCircleLinesV(p, r * 1.12f, Theme::accent);
            } else if (appearance.surface == SurfaceStyle::Rocky) {
                DrawCircleV({p.x + r * 0.35f, p.y - r * 0.10f},
                            r * 0.16f, Fade(BLACK, 0.26f));
                DrawCircleV({p.x - r * 0.32f, p.y + r * 0.27f},
                            r * 0.11f, Fade(WHITE, 0.18f));
            } else if (appearance.surface == SurfaceStyle::Banded) {
                DrawLineEx({p.x - r * 0.85f, p.y - r * 0.1f},
                           {p.x + r * 0.85f, p.y - r * 0.1f},
                           0.09f * r, Fade(BLACK, 0.28f));
                DrawLineEx({p.x - r * 0.7f, p.y + r * 0.35f},
                           {p.x + r * 0.7f, p.y + r * 0.35f},
                           0.07f * r, Fade(WHITE, 0.20f));
            } else if (appearance.surface == SurfaceStyle::Cratered) {
                DrawCircleV({p.x + r * 0.38f, p.y - r * 0.18f},
                            r * 0.13f, Fade(BLACK, 0.3f));
                DrawCircleV({p.x - r * 0.2f, p.y + r * 0.4f},
                            r * 0.10f, Fade(BLACK, 0.25f));
            }
    }
}

void Renderer::drawBodyLabels(const Simulation& sim) const {
    if (!ViewSettings::labels()) return;
    for (std::size_t i = 0; i < sim.bodyCount(); ++i) {
        const CelestialBody& b = sim.body(i);
        Vector2 p;
        if (!project(b.position(), p)) continue;
        float r = bodyScreenRadius(b);
        std::string label = std::to_string(i + 1) + " " + b.name();
        if (b.name().empty()) label = std::to_string(i + 1) + " " + bodyDisplayName(b);
        Theme::drawText(label.c_str(), static_cast<int>(p.x + r + 6),
                        static_cast<int>(p.y - 7), 16, Theme::text);
    }
}

void Renderer::drawScreenArrow(Vector2 st, Vector2 end, Color col) const {
    float dx = end.x - st.x;
    float dy = end.y - st.y;
    float l = std::sqrt(dx * dx + dy * dy);
    if (l < 3.0f) return;
    DrawLineEx(st, end, 3.0f, col);
    Vector2 left = {end.x - dx / l * 13.0f - dy / l * 6.0f,
                    end.y - dy / l * 13.0f + dx / l * 6.0f};
    Vector2 rt = {end.x - dx / l * 13.0f + dy / l * 6.0f,
                     end.y - dy / l * 13.0f - dx / l * 6.0f};
    DrawTriangle(end, left, rt, col);
}

void Renderer::drawLaunchVectors(const Simulation& sim,
                                 const std::vector<VectorND>* velocities) const {
    if (velocities == nullptr) return;
    std::size_t count = std::min(sim.bodyCount(), velocities->size());
    for (std::size_t i = 0; i < count; ++i) {
        const CelestialBody& b = sim.body(i);
        const VectorND& v = (*velocities)[i];
        if (v.dimension() != sim.dimension() || v.norm() < 0.000001) continue;
        Vector2 st;
        Vector2 end;
        if (!project(b.position(), st) ||
            !project(b.position() + v * 10.0, end)) continue;
        DrawCircleLinesV(st, 8.0f, Theme::active);
        drawScreenArrow(st, end, Theme::active);
    }
}

void Renderer::drawPlacementPreview(const VectorND* p, Vector2 dragEnd) const {
    if (p == nullptr) return;
    Vector2 st;
    if (!project(*p, st)) return;
    DrawCircleV(st, 11, Fade(Theme::active, 0.18f));
    DrawCircleLinesV(st, 8, Theme::active);
    float dx = dragEnd.x - st.x;
    float dy = dragEnd.y - st.y;
    float l = std::sqrt(dx * dx + dy * dy);
    if (l < 3.0f) {
        Theme::drawText("Отпустите: без скорости", static_cast<int>(st.x + 14),
                        static_cast<int>(st.y - 20), 15, Theme::text);
        return;
    }
    DrawLineEx(st, dragEnd, 1.5f, Fade(Theme::active, 0.35f));
    VectorND v = velocityFromDrag(static_cast<int>(st.x),
                                          static_cast<int>(st.y),
                                          static_cast<int>(dragEnd.x),
                                          static_cast<int>(dragEnd.y));
    Vector2 arrowEnd = {st.x - dx, st.y - dy};
    Vector2 projectedEnd;
    if (project(*p + v * 10.0, projectedEnd)) arrowEnd = projectedEnd;
    drawScreenArrow(st, arrowEnd, Theme::active);
    std::string speed = "Скорость: " + readableNumber(DisplayUnits::speedValue(v.norm(), ViewSettings::kilometersPerHour())) +
                        " " + (ViewSettings::kilometersPerHour() ? "км/ч" : "м/с");
    Theme::drawText(speed.c_str(),
                    static_cast<int>(arrowEnd.x + 12), static_cast<int>(arrowEnd.y - 20),
                    15, Theme::text);
}

void Renderer::drawGroups(int k1, bool isObs) const {
    int bottom = GetScreenHeight() - PALETTE_H;
    Theme::surface(0, TOP_H, GROUP_W, bottom - TOP_H);
    DrawLine(GROUP_W - 1, TOP_H, GROUP_W - 1, bottom, Theme::border);
    Theme::eyeMark(GROUP_W - 26, TOP_H + 25, 9.0f, Theme::accent);
    Theme::drawText("КАТАЛОГ ТЕЛ", 16, TOP_H + 16, 14, Theme::text);
    DrawLine(10, TOP_H + 42, GROUP_W - 10, TOP_H + 42, Theme::border);
    BeginScissorMode(0, TOP_H + 42, GROUP_W, bottom - TOP_H - 42);
    int top = TOP_H + 48 - cs;
    for (int g = 0; g < bodyGroupCount(); ++g) {
        Rectangle bounds = {10.0f, static_cast<float>(top), static_cast<float>(GROUP_W - 20), 38.0f};
        if (top + 38 >= TOP_H + 42 && top < bottom) {
            Theme::button(bounds, eg[g] && !isObs, !isObs);
            int size = 14;
            while (size > 11 && Theme::textWidth(bodyGroupName(g), size) > GROUP_W - 48) --size;
            Theme::drawText(eg[g] ? "−" : "+", 18, top + 8, 18, Theme::active);
            Theme::drawText(bodyGroupName(g), 37, top + (38 - size) / 2, size, Theme::text);
        }
        top += 44;
        if (!eg[g]) continue;
        for (int sl = 0; sl < bodyCountInGroup(g); ++sl) {
            int k = bodyTypeInGroup(g, sl);
            if (top + 30 >= TOP_H + 42 && top < bottom) {
                Rectangle item = {22.0f, static_cast<float>(top), static_cast<float>(GROUP_W - 32), 30.0f};
                Theme::button(item, k == k1 && !isObs, !isObs);
                DrawCircle(34, top + 15, 5, toColor(bodyOption(k).col));
                int size = 13;
                while (size > 10 && Theme::textWidth(bodyOption(k).n, size) > GROUP_W - 62) --size;
                Theme::drawText(bodyOption(k).n, 46, top + (30 - size) / 2, size, Theme::text);
            }
            top += 34;
        }
    }
    EndScissorMode();
    if (catalogMaxScroll() > 0) {
        float track = static_cast<float>(bottom - TOP_H - 52);
        float viewport = static_cast<float>(bottom - TOP_H);
        float thumb = std::max(28.0f, track * viewport / catalogcontentHeight());
        float offset = (track - thumb) * cs / catalogMaxScroll();
        DrawRectangle(GROUP_W - 5, TOP_H + 46 + static_cast<int>(offset),
                      2, static_cast<int>(thumb), Theme::border);
    }
}

void Renderer::drawControls(double timeScale, const char* mn,
                            bool isObs) const {
    int sceneWidth = GetScreenWidth() - PANEL_W;
    int top = GetScreenHeight() - PALETTE_H;
    Theme::surface(GROUP_W, top, sceneWidth - GROUP_W, PALETTE_H);
    DrawLine(GROUP_W, top, sceneWidth, top, Theme::border);
    Theme::drawText("СКОРОСТЬ ВРЕМЕНИ", GROUP_W + 16, top + 12, 16, Theme::muted);
    std::string speed = readableNumber(timeScale) + "x";
    Theme::drawText(speed.c_str(), sceneWidth - 24 - Theme::textWidth(speed.c_str(), 17),
                    top + 12, 17, Theme::text);
    int left = GROUP_W + 32;
    int rt = sceneWidth - 32;
    int railY = top + 61;
    DrawLineEx({static_cast<float>(left), static_cast<float>(railY)},
               {static_cast<float>(rt), static_cast<float>(railY)}, 5.0f, Theme::border);
    float fraction = std::clamp(static_cast<float>((timeScale - 0.1) / 3.9), 0.0f, 1.0f);
    int thumbX = left + static_cast<int>((rt - left) * fraction);
    DrawLineEx({static_cast<float>(left), static_cast<float>(railY)},
               {static_cast<float>(thumbX), static_cast<float>(railY)}, 5.0f, Theme::accent);
    DrawCircle(thumbX, railY, 10, isObs ? Theme::muted : Theme::text);
    DrawCircleLines(thumbX, railY, 12, Theme::accent);
    Theme::drawText("0,1×", left - 12, top + 72, 12, Theme::muted);
    Theme::drawText("4×", rt - 12, top + 72, 12, Theme::muted);
    int width = sceneWidth - GROUP_W - 32;
    int count = 3;
    int cell = (width - (count - 1) * 8) / count;
    const char* labels[] = {"ЭЙЛЕР", "РУНГЕ-КУТТА", "ВЕРЛЕ"};
    const char* names[] = {"Эйлер", "Рунге-Кутта", "Верле"};
    for (int ix = 0; ix < 3; ++ix) {
        Rectangle button = {static_cast<float>(GROUP_W + 16 + ix * (cell + 8)),
                            static_cast<float>(top + 90), static_cast<float>(cell), 40.0f};
        Theme::button(button, std::string(mn) == names[ix], !isObs);
        Theme::centeredText(labels[ix], button, 15, Theme::text);
    }
    Theme::drawText(isObs ? "ПКМ: редактор" : "ЛКМ: разместить тело  ·  ПКМ: наблюдатель",
                    GROUP_W + 16, top + 132, 13, Theme::muted);
}

void Renderer::drawObjectPanel(const Simulation& sim, int bi,
                               const char* mi, bool isMi,
                               bool isObs,
                               const IntegrationReadout* readout) {
    if (pb != bi) { ps = 0; pb = bi; }
    int left = GetScreenWidth() - PANEL_W;
    int x = left + 18;
    Theme::surface(left, TOP_H, PANEL_W, GetScreenHeight() - TOP_H);
    DrawLine(left, TOP_H, left, GetScreenHeight(), Theme::border);
    Theme::drawText("СВОЙСТВА ТЕЛА", x, TOP_H + 18, 18, Theme::text);
    if (bi >= 0 && lab) {
        Rectangle edit{static_cast<float>(left + 210), 78, 144, 28};
        Theme::button(edit, false, !isObs);
        Theme::centeredText("ПАРАМЕТРЫ", edit, 13, Theme::text);
    }
    DrawLine(x, TOP_H + 51, GetScreenWidth() - 18, TOP_H + 51, Theme::border);
    if (bi < 0 || static_cast<std::size_t>(bi) >= sim.bodyCount()) {
        Rectangle hint = {static_cast<float>(x), static_cast<float>(TOP_H + 70),
                          static_cast<float>(PANEL_W - 36), 112};
        DrawRectangleRounded(hint, 0.06f, 6, Theme::panelAlt);
        DrawRectangleRoundedLinesEx(hint, 0.06f, 6, 1, Theme::border);
        Theme::centeredText("ТЕЛО НЕ ВЫБРАНО", {hint.x + 10, hint.y + 21, hint.width - 20, 26},
                            17, Theme::text);
        Theme::centeredText(isObs ? "ПКМ — вернуться к редактированию" :
                            "Нажмите на тело на сцене",
                            {hint.x + 10, hint.y + 65, hint.width - 20, 24},
                            15, Theme::muted);
        Theme::drawText("В ПРОСТРАНСТВЕ", x, TOP_H + 219, 14, Theme::muted);
        Theme::drawText(TextFormat("%i тел", static_cast<int>(sim.bodyCount())),
                        x, TOP_H + 246, 21, Theme::text);
        DrawLine(x, TOP_H + 292, GetScreenWidth() - 18, TOP_H + 292, Theme::border);
        Theme::drawText("УПРАВЛЕНИЕ", x, TOP_H + 314, 14, Theme::accent);
        Theme::drawText("ЛКМ  выбор и размещение", x, TOP_H + 346, 15, Theme::muted);
        Theme::drawText("ПКМ  режим наблюдателя", x, TOP_H + 374, 15, Theme::muted);
        Theme::drawText("WASD  перемещение камеры", x, TOP_H + 402, 15, Theme::muted);
        Theme::drawText("HOME  вернуть камеру", x, TOP_H + 430, 15, Theme::muted);
        return;
    }
    BeginScissorMode(left, TOP_H + 52, PANEL_W, GetScreenHeight() - TOP_H - 52);
    int top = TOP_H - ps;
    const CelestialBody& b = sim.body(bi);
    Color col = toColor(b.appearance().col);
    DrawCircle(x + 16, top + 67, 16, col);
    Theme::fitText(b.name().empty() ? bodyDisplayName(b) : b.name().c_str(),
                   {static_cast<float>(x + 44), static_cast<float>(top + 56),
                    static_cast<float>(PANEL_W - 80), 26}, 19, Theme::text);
    Theme::fitText((std::string("Тело ") + std::to_string(bi + 1) + " · " + bodyDisplayName(b)).c_str(),
                   {static_cast<float>(x), static_cast<float>(top + 94),
                    static_cast<float>(PANEL_W - 36), 22}, 15, Theme::muted);
    std::string m = "Масса: " +
                       readableNumber(b.mass() * DisplayUnits::tonnesPerMassUnit) + " т";
    Theme::fitText(m.c_str(),
                   {static_cast<float>(x), static_cast<float>(top + 120),
                    static_cast<float>(PANEL_W - 36), 25}, 17, Theme::text);
    std::string speed = "Скорость: " +
                        readableNumber(DisplayUnits::speedValue(b.velocity().norm(), ViewSettings::kilometersPerHour())) +
                        " " + (ViewSettings::kilometersPerHour() ? "км/ч" : "м/с");
    Theme::fitText(speed.c_str(),
                   {static_cast<float>(x), static_cast<float>(top + 148),
                    static_cast<float>(PANEL_W - 36), 24}, 16, Theme::muted);
    if (isObs) {
        Theme::drawText("ТОЛЬКО ПРОСМОТР", x, top + 197, 15, Theme::accent);
    } else {
        Theme::drawText("НОВАЯ МАССА, т", x,
                        top + 177, 14, Theme::accent);
        Rectangle field = {static_cast<float>(x), static_cast<float>(top + 197),
                           static_cast<float>(PANEL_W - 36), 36};
        DrawRectangleRounded(field, 0.10f, 6, Theme::panelAlt);
        DrawRectangleRoundedLinesEx(field, 0.10f, 6, 1,
                                    isMi ? Theme::active : Theme::border);
        Theme::fitText(mi[0] == '\0' ? "Например: 1,5 млн" : mi,
                        {static_cast<float>(x + 12), static_cast<float>(top + 205),
                         PANEL_W - 60.0f, 26}, 17,
                        mi[0] == '\0' ? Theme::muted : Theme::text);
        Rectangle apply = {static_cast<float>(x), static_cast<float>(top + 241), 160, 34};
        Rectangle remove = {static_cast<float>(x + 172), static_cast<float>(top + 241), 162, 34};
        Theme::button(apply, false, true);
        Theme::button(remove, false, true);
        Theme::centeredText("ПРИМЕНИТЬ", apply, 15, Theme::text);
        Theme::centeredText("УДАЛИТЬ", remove, 15, Theme::text);
    }
    std::string r = "Радиус на сцене: " + readableNumber(b.appearance().r);
    Theme::fitText(r.c_str(),
                   {static_cast<float>(x), static_cast<float>(top + 286),
                    static_cast<float>(PANEL_W - 36), 22}, 14, Theme::muted);
    DrawLine(x, top + 315, GetScreenWidth() - 18, top + 315, Theme::border);
    Theme::drawText("ПОЛОЖЕНИЕ, ед. сцены", x, top + 326,
                    14, Theme::accent);
    for (std::size_t ax = 0; ax < b.position().dimension(); ++ax) {
        std::string coordinate = std::string(1, "XYZ"[ax]) + "   " +
                                 readableNumber(b.position()[ax]);
        Theme::drawText(coordinate.c_str(),
                        x, top + 352 + static_cast<int>(ax) * 24, 16, Theme::text);
    }
    int velocityY = top + 360 + static_cast<int>(b.position().dimension()) * 24;
    Theme::drawText(TextFormat("СКОРОСТЬ, %s", (ViewSettings::kilometersPerHour() ? "км/ч" : "м/с")), x, velocityY,
                    14, Theme::accent);
    for (std::size_t ax = 0; ax < b.velocity().dimension(); ++ax) {
        std::string component = std::string(1, "XYZ"[ax]) + "   " +
                                readableNumber(DisplayUnits::speedValue(b.velocity()[ax], ViewSettings::kilometersPerHour()));
        Theme::drawText(component.c_str(),
                        x, velocityY + 26 + static_cast<int>(ax) * 24, 16, Theme::text);
    }
    int y = velocityY + 92;
    auto line = [&](const std::string& text, Color col = Theme::text) {
        Theme::fitText(text.c_str(), {static_cast<float>(x), static_cast<float>(y),
                       PANEL_W - 40.0f, 22}, 14, col);
        y += 24;
    };
    auto n = [](double val) { return readableNumber(val); };
    auto vectorText = [&](const VectorND& v) { return "(" + n(v[0]) + "; " + n(v[1]) + ")"; };
    DrawLine(x, y - 8, GetScreenWidth() - 18, y - 8, Theme::border);
    line("РАСЧЁТ ОДНОГО ШАГА", Theme::accent);
    line("Числа ниже — в единицах модели", Theme::muted);
    if (!readout || !readout->valid) {
        line("Запустите время, чтобы увидеть расчёт", Theme::muted);
    } else {
        const auto& ir = *readout;
        line("t = " + n(ir.t) + "; h = " + n(ir.dt));
        line("Снимок обновляется каждые 0,5 с", Theme::muted);
        line("НЬЮТОНОВСКОЕ ПРИТЯЖЕНИЕ", Theme::accent);
        line("a_j = G * M_j * dr / max(r; 1)^3");
        line("dr = p_j - p; r*r = dr.x*dr.x + dr.y*dr.y");
        line("При r < 1 сила сглажена", Theme::muted);
        if (ir.source >= 0) {
            line("Наибольший вклад: тело " + std::to_string(ir.source + 1), Theme::muted);
            line("G = " + n(ir.gc) + "; M_j = " + n(ir.sourceMass));
            line("dr = " + vectorText(ir.df));
            line("r*r = " + n(ir.df.squaredNorm()));
            double denominator = std::pow(std::max(ir.df.norm(), 1.0), 3);
            for (int ax = 0; ax < 2; ++ax) {
                line(std::string("a_j.") + "XY"[ax] + " = " + n(ir.gc) + " * " + n(ir.sourceMass));
                line("  * (" + n(ir.df[ax]) + ") / " + n(denominator) + " = " + n(ir.pairAcceleration[ax]));
            }
        } else {
            line("Других тел нет: a = (0; 0)", Theme::muted);
        }
        line("a = сумма вкладов всех тел");
        line("a0 = " + vectorText(ir.as[0]));
        line("F = m * a; m = " + n(ir.m));
        for (int ax = 0; ax < 2; ++ax) {
            line(std::string("F.") + "XY"[ax] + " = " + n(ir.m) + " * (" + n(ir.as[0][ax]) + ")");
            line("  = " + n(ir.m * ir.as[0][ax]));
        }
        line(ir.stages == 1 ? "МЕТОД ЭЙЛЕРА" : ir.stages == 2 ?
             "МЕТОД ВЕРЛЕ" : "МЕТОД РУНГЕ-КУТТЫ", Theme::accent);
        VectorND v = ir.v0;
        VectorND a = ir.as[0];
        if (ir.stages == 4) {
            line("k = (v; a) — производные состояния");
            line("k1 = f(s0); k2 = f(s0 + k1*h/2)");
            line("k3 = f(s0 + k2*h/2); k4 = f(s0 + k3*h)");
            for (int stage = 0; stage < 4; ++stage) {
                line("k" + std::to_string(stage + 1) + ": v = " + vectorText(ir.vs[stage]));
                line("      a = " + vectorText(ir.as[stage]));
            }
            line("v* = (v1 + 2*v2 + 2*v3 + v4) / 6");
            line("a* = (a1 + 2*a2 + 2*a3 + a4) / 6");
            v = (ir.vs[0] + ir.vs[1]*2 + ir.vs[2]*2 + ir.vs[3]) * (1.0/6);
            a = (ir.as[0] + ir.as[1]*2 + ir.as[2]*2 + ir.as[3]) * (1.0/6);
            line("v* = " + vectorText(v));
            line("a* = " + vectorText(a));
        } else if (ir.stages == 2) {
            line("a1 — ускорение в новом положении");
            line("a1 = " + vectorText(ir.as[1]));
        }
        line(ir.stages == 2 ? "p1 = p0 + v0*h + a0*h*h/2" :
             ir.stages == 4 ? "p1 = p0 + v* * h" : "p1 = p0 + v0*h");
        for (int ax = 0; ax < 2; ++ax) {
            line(std::string("p1.") + "XY"[ax] + " = " + n(ir.p0[ax]) + " + (" + n(v[ax]) + ") * " + n(ir.dt));
            line((ir.stages == 2 ? "  + (" + n(ir.as[0][ax]) + ") * " + n(ir.dt) + " * " + n(ir.dt) + " / 2" : "")
                 + " = " + n(ir.p1[ax]));
        }
        line(ir.stages == 2 ? "v1 = v0 + (a0 + a1)*h/2" :
             ir.stages == 4 ? "v1 = v0 + a* * h" : "v1 = v0 + a0*h");
        for (int ax = 0; ax < 2; ++ax) {
            line(std::string("v1.") + "XY"[ax] + " = " + n(ir.v0[ax]) + " + (" + n(a[ax]) +
                 (ir.stages == 2 ? " + " + n(ir.as[1][ax]) : "") + ")");
            line("  * " + n(ir.dt) + (ir.stages == 2 ? " / 2" : "") + " = " + n(ir.v1[ax]));
        }
    }
    ph = y + ps - TOP_H - 52 + 16;
    EndScissorMode();
    int viewport = GetScreenHeight() - TOP_H - 52;
    ps = std::clamp(ps, 0, std::max(0, ph - viewport));
    if (ph > viewport) {
        int height = std::max(20, viewport * viewport / ph);
        int offset = ps * (viewport - height) / (ph - viewport);
        DrawRectangle(GetScreenWidth() - 5, TOP_H + 52 + offset, 3, height, Theme::accent);
    }
}

void Renderer::drawLeftFooter(bool isPause, bool isObs, bool isStart) const {
    int top = GetScreenHeight() - PALETTE_H;
    Theme::surface(0, top, GROUP_W, PALETTE_H);
    Theme::drawText("СИМУЛЯЦИЯ", 16, top + 13, 14, Theme::muted);
    Rectangle pause = {10, static_cast<float>(top + 40), GROUP_W - 20.0f, 42};
    Rectangle reset = {10, static_cast<float>(top + 92), GROUP_W - 20.0f, 42};
    Theme::button(pause, false, !isObs);
    Theme::button(reset, false, !isObs);
    Theme::centeredText(isPause ? (isStart ? "ЗАПУСТИТЬ" : "ПРОДОЛЖИТЬ")
                              : "ПАУЗА",
                        pause, 17, Theme::text);
    Theme::centeredText("СБРОС", reset, 17, Theme::text);
}

void Renderer::drawInfo(const Simulation& sim, const char* mn,
                        bool isPause,
                        bool isObs,
                        const char* message) const {
    int width = GetScreenWidth();
    Theme::surface(0, 0, width, TOP_H);
    DrawLine(0, TOP_H - 1, width, TOP_H - 1, Theme::border);
    std::string status = "2D  ·  ТЕЛ " + std::to_string(sim.bodyCount()) +
                         "  ·  ВРЕМЯ " + readableNumber(sim.time()) +
                         "  ·  ЭНЕРГИЯ " + readableNumber(sim.totalEnergy()) +
                         "  ·  " + mn + "  ·  " +
                         (isPause ? "ПАУЗА" : "РАБОТАЕТ");
    BeginScissorMode(0, 0, width - 385, TOP_H);
    Theme::fitText(status.c_str(), {16, 9, static_cast<float>(width - 417), 24},
                   17, Theme::text);
    Theme::fitText(isObs ? "НАБЛЮДАТЕЛЬ  ·  ПКМ или Esc — редактор  ·  HOME — центр камеры" :
                    "РЕДАКТОР  ·  P пуск/пауза  ·  R сброс  ·  B блокнот  ·  F1 справка  ·  HOME камера",
                   {16, 37, static_cast<float>(width - 417), 20}, 13, Theme::muted);
    EndScissorMode();
    Rectangle saveButton = {static_cast<float>(width - 370), 12, 130, 39};
    Rectangle menuButton = {static_cast<float>(width - 230), 12, 108, 39};
    Rectangle exitButton = {static_cast<float>(width - 112), 12, 100, 39};
    Theme::button(saveButton, false, true);
    Theme::button(menuButton, false, true);
    Theme::button(exitButton, false, true);
    Theme::centeredText("СОХРАНИТЬ", saveButton, 15, Theme::text);
    Theme::centeredText("МЕНЮ", menuButton, 17, Theme::text);
    Theme::centeredText("ВЫХОД", exitButton, 17, Theme::text);
    if (message != nullptr && message[0] != '\0') {
        Theme::drawText(message, GROUP_W + 16, TOP_H + 12, 17, Theme::active);
    }
}

void Renderer::draw(const Simulation& sim, const char* mn,
                    bool isPause, int k,
                    bool isObs, const char* message,
                    const VectorND* pendingPosition, Vector2 dragEnd,
                    int bi, const char* mi, bool isMi,
                    const std::vector<VectorND>* launchVelocities,
                    double timeScale, const IntegrationReadout* readout,
                    const char* sceneName) {
    BeginDrawing();
    ClearBackground(Theme::background);
    DrawRectangleGradientV(GROUP_W, TOP_H,
                           GetScreenWidth() - PANEL_W - GROUP_W,
                           GetScreenHeight() - TOP_H - PALETTE_H,
                           {11, 10, 13, 255}, Theme::background);
    int sceneWidth = GetScreenWidth() - PANEL_W - GROUP_W;
    int sceneHeight = GetScreenHeight() - TOP_H - PALETTE_H;
    BeginScissorMode(GROUP_W, TOP_H, sceneWidth, sceneHeight);
    if (ViewSettings::effects()) {
        float gl = 0.88f + 0.12f * sinf(static_cast<float>(GetTime()) * 0.55f);
        drawCircleGradient({static_cast<float>(GROUP_W + sceneWidth / 4),
                            static_cast<float>(TOP_H + sceneHeight / 3)},
                           230, {82, 20, 32, static_cast<unsigned char>(23 * gl)}, {82, 20, 32, 0});
        drawCircleGradient({static_cast<float>(GROUP_W + sceneWidth * 3 / 4),
                            static_cast<float>(TOP_H + sceneHeight * 2 / 3)},
                           190, {66, 30, 40, static_cast<unsigned char>(18 * gl)}, {66, 30, 40, 0});
    }
    for (int i = 0; i < 180; ++i) {
        int x = GROUP_W + ((i * 193 + 37) % sceneWidth);
        int y = TOP_H + ((i * 137 + 53 + i * i * 7) % sceneHeight);
        float size = (i % 17 == 0) ? 2.0f : 1.0f;
        Color star = (i % 5 == 0) ? Color{210, 141, 152, 155}
                                  : Color{164, 162, 171, 90};
        DrawCircle(x, y, size, star);
        if (ViewSettings::effects() && i % 29 == 0) {
            drawCircleGradient({static_cast<float>(x), static_cast<float>(y)},
                               9, Fade(star, 0.18f), Fade(star, 0));
        }
        if (ViewSettings::effects() && i % 47 == 0) {
            DrawLine(x - 3, y, x + 3, y, Fade(Theme::accent, 0.34f));
            DrawLine(x, y - 3, x, y + 3, Fade(Theme::accent, 0.34f));
        }
    }
    BeginMode2D(camera2D());
    drawBackground();
    drawTrails();
    drawBodies(sim);
    EndMode2D();
    if (lab) lab->drawScene(camera2D());
    drawBodyLabels(sim);
    if (sim.bodyCount() == 0) {
        Rectangle hint = {static_cast<float>(GROUP_W + sceneWidth / 2 - 200),
                          static_cast<float>(TOP_H + sceneHeight / 2 - 72), 400, 144};
        DrawRectangleRounded(hint, 0.06f, 6, Fade(Theme::panel, 0.94f));
        DrawRectangleRoundedLinesEx(hint, 0.06f, 6, 1, Theme::border);
        Theme::centeredText("ПУСТОЕ ПРОСТРАНСТВО", {hint.x + 12, hint.y + 21, 376, 28},
                            19, Theme::text);
        Theme::centeredText("1  Выберите тип тела слева", {hint.x + 12, hint.y + 62, 376, 24},
                            15, Theme::muted);
        Theme::centeredText("2  Щёлкните на поле или потяните для запуска",
                            {hint.x + 12, hint.y + 91, 376, 24}, 14, Theme::muted);
    }
    if (isPause) drawLaunchVectors(sim, launchVelocities);
    if (bi >= 0 && static_cast<std::size_t>(bi) < sim.bodyCount()) {
        Vector2 screen;
        if (project(sim.body(bi).position(), screen)) {
            float r = bodyScreenRadius(sim.body(bi));
            if (r < 12.0f) r = 12.0f;
            DrawCircleLinesV(screen, r + 7.0f, Theme::active);
        }
    }
    if (!isObs) {
        drawPlacementPreview(pendingPosition, dragEnd);
    }
    VectorND ax(sim.dimension());
    Vector2 screen;
    ax[0] = 18;
    if (project(ax, screen)) Theme::drawText("X", static_cast<int>(screen.x), static_cast<int>(screen.y), 17, Theme::accent);
    ax[0] = 0;
    ax[1] = 18;
    if (project(ax, screen)) Theme::drawText("Y", static_cast<int>(screen.x), static_cast<int>(screen.y), 17, Theme::muted);
    EndScissorMode();
    drawGroups(k, isObs);
    drawLeftFooter(isPause, isObs, sim.time() == 0);
    drawControls(timeScale, mn, isObs);
    if (!lab || !lab->coversProperties()) drawObjectPanel(sim, bi, mi, isMi, isObs, readout);
    drawInfo(sim, mn, isPause, isObs, message);
    if (lab) lab->draw(sim, bi, isObs);
    if (sceneName != nullptr) {
        int cx = GetScreenWidth() / 2;
        int cy = GetScreenHeight() / 2;
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.72f));
        Rectangle box = {static_cast<float>(cx - 250), static_cast<float>(cy - 125), 500, 250};
        DrawRectangleRounded(box, 0.04f, 6, Theme::panel);
        DrawRectangleRoundedLinesEx(box, 0.04f, 6, 1, Theme::accent);
        Theme::drawText("СОХРАНИТЬ ПРОЕКТ", cx - 220, cy - 96, 22, Theme::text);
        Theme::drawText("Название сцены", cx - 220, cy - 50, 15, Theme::muted);
        Rectangle field = {static_cast<float>(cx - 220), static_cast<float>(cy - 24), 440, 44};
        DrawRectangleRounded(field, 0.08f, 6, Theme::panelAlt);
        DrawRectangleRoundedLinesEx(field, 0.08f, 6, 1, Theme::border);
        BeginScissorMode(cx - 210, cy - 19, 420, 35);
        Theme::fitText(sceneName, {static_cast<float>(cx - 210),
                                   static_cast<float>(cy - 12), 420, 26},
                       18, Theme::text);
        EndScissorMode();
        Rectangle confirm = {static_cast<float>(cx - 220), static_cast<float>(cy + 48), 210, 48};
        Rectangle cancel = {static_cast<float>(cx + 10), static_cast<float>(cy + 48), 210, 48};
        Theme::button(confirm, false, true);
        Theme::button(cancel, false, true);
        Theme::centeredText("СОХРАНИТЬ", confirm, 16, Theme::text);
        Theme::centeredText("ОТМЕНА", cancel, 16, Theme::text);
    }
    EndDrawing();
}
