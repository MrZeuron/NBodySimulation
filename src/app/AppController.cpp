#include "AppController.h"
#include "../visualization/Theme.h"
#include "../visualization/NumberFormat.h"
#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

AppController::AppController()
    : g2(0.2),
      si(&ver),
      mn("Верле"), k1(-1), bi(-1),
      isPlace(false), isObs(false),
      p0(2),
      x0(0), y0(0),
      isMi(false), isPause(false),
      p7(2), v7(2),
      isRun(true), isExit(false) {
    std::vector<const CelestialBody*> empty;
    sim = std::make_unique<Simulation>(empty, g2, ver, 0.02);
}

const Simulation& AppController::simulation() const {
    return *sim;
}

bool AppController::exitRequested() const {
    return isExit;
}

void AppController::placeBody(int k, const VectorND& p) {
    placeBody(k, p, VectorND(p.dimension()));
}

void AppController::placeBody(int k, const VectorND& p,
                              const VectorND& v) {
    if (k < 0 || k >= bodyTypeCount()) {
        throw std::invalid_argument("Сначала выберите тело слева");
    }
    std::unique_ptr<CelestialBody> b = createBody(k, p);
    b->setVelocity(v);
    std::size_t previousCount = sim->bodyCount();
    sim->addBody(*b);
    if (sim->bodyCount() > previousCount) {
        vLaunch.push_back(v);
    } else {
        vLaunch.assign(sim->bodyCount(), VectorND(sim->dimension()));
        ren.clearTrails();
    }
    ren.record(*sim);
}

void AppController::handleKey(char key) {
    switch (key) {
    case ' ':
        isPause = !isPause;
        break;
    case 'r':
    case 'R':
        sim->reset();
        sb = 0.0;
        bi7 = -1;
        ir.valid = false;
        ren.clearTrails();
        ren.record(*sim);
        vLaunch.clear();
        msg.clear();
        break;
    case '1':
        si = &eul;
        mn = "Эйлер";
        bi7 = -1;
        ir.valid = false;
        break;
    case '2':
        si = &rk;
        mn = "Рунге-Кутта";
        bi7 = -1;
        ir.valid = false;
        break;
    case '3':
        si = &ver;
        mn = "Верле";
        bi7 = -1;
        ir.valid = false;
        break;
    case '+':
    case '=':
        if (ren.scale() * 1.1 <= 5.0) {
            ren.setScale(ren.scale() * 1.1);
        }
        break;
    case '-':
        if (ren.scale() / 1.1 >= 0.1) {
            ren.setScale(ren.scale() / 1.1);
        }
        break;
    case 'q':
    case 'Q':
        isExit = true;
        isRun = false;
        break;
    case 27:
        isRun = false;
        break;
    default:
        break;
    }
    sim->setIntegrator(*si);
}

void AppController::applyMass() {
    if (bi < 0 || static_cast<std::size_t>(bi) >= sim->bodyCount()) return;
    try {
        double tonnes = parseReadableNumber(mi);
        double m = tonnes / DisplayUnits::tonnesPerMassUnit;
        if (!std::isfinite(m) || m <= 0.0) {
            throw std::invalid_argument("Invalid mass");
        }
        sim->setBodyMass(static_cast<std::size_t>(bi), m);
        bi7 = -1;
        ir.valid = false;
        ren.clearTrails();
        ren.record(*sim);
        mi.clear();
        isMi = false;
        msg = "Масса изменена";
    } catch (const std::exception&) {
        msg = "Введите положительное число";
    }
}

void AppController::handleMassInput() {
    int ch = GetCharPressed();
    while (ch != 0) {
        if ((ch >= '0' && ch <= '9') || ch == '.' ||
             ch == ',' || ch == ' ' || ch == '+' ||
             (ch >= 0x0400 && ch <= 0x04FF)) {
            int bytes = 0;
            const char* letter = CodepointToUTF8(ch, &bytes);
            if (mi.size() + bytes <= 64) mi.append(letter, bytes);
        }
        ch = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !mi.empty()) {
        while (!mi.empty() &&
               (static_cast<unsigned char>(mi.back()) & 0xC0) == 0x80) {
            mi.pop_back();
        }
        if (!mi.empty()) mi.pop_back();
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) applyMass();
    if (IsKeyPressed(KEY_ESCAPE)) isMi = false;
    while (GetKeyPressed() != 0) {}
}

void AppController::toggleObserverMode() {
    isObs = !isObs;
    isPlace = false;
    isMi = false;
    msg.clear();
}

void AppController::refreshIntegrationReadout() {
    if (bi < 0 || static_cast<std::size_t>(bi) >= sim->bodyCount()) {
        bi7 = -1;
        ir.valid = false;
        return;
    }
    const CelestialBody& b = sim->body(static_cast<std::size_t>(bi));
    if (bi7 != bi || sim->time() < t7) {
        bi7 = bi;
        t7 = sim->time();
        wt7 = GetTime();
        p7 = b.position();
        v7 = b.velocity();
        ir.valid = false;
        return;
    }
    double interval = sim->time() - t7;
    if (GetTime() - wt7 < 0.5 || interval <= 0.0) return;
    ir.interval = interval;
    ir.displacement = (b.position() - p7).norm();
    ir.speedChange = b.velocity().norm() - v7.norm();
    ir.a = (b.velocity() - v7).norm() / interval;
    ir.valid = true;
    t7 = sim->time();
    wt7 = GetTime();
    p7 = b.position();
    v7 = b.velocity();
}

void AppController::handleMouse() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        toggleObserverMode();
        return;
    }
    Vector2 mouse = GetMousePosition();
    if (isObs) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            double next = ren.scale() * (wheel > 0.0f ? 1.1 : 1.0 / 1.1);
            if (next >= 0.1 && next <= 5.0) ren.setScale(next);
        }
        return;
    }
    if (dragTs) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            double fraction = 0.0;
            int sliderY = GetScreenHeight() - 150 + 61;
            int sliderX = std::clamp(static_cast<int>(mouse.x), 222,
                                     GetScreenWidth() - 370 - 32);
            if (ren.timeScaleAt(sliderX, sliderY, fraction)) {
                ts = std::round((0.1 + 3.9 * fraction) * 10.0) / 10.0;
            }
        } else {
            dragTs = false;
        }
        return;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        double fraction = 0.0;
        if (ren.timeScaleAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y), fraction)) {
            ts = std::round((0.1 + 3.9 * fraction) * 10.0) / 10.0;
            dragTs = true;
            return;
        }
        int method = ren.integratorAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y));
        if (method >= 0) {
            handleKey(static_cast<char>('1' + method));
            return;
        }
        if (ren.exitButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            isExit = true;
            isRun = false;
            return;
        }
        if (ren.menuButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            isRun = false;
            return;
        }
        if (ren.pauseButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            handleKey(' ');
            return;
        }
        if (ren.resetButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            handleKey('r');
            bi = -1;
            isMi = false;
            return;
        }
        if (ren.massFieldAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            if (bi >= 0) isMi = true;
            return;
        }
        if (ren.applyMassAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            applyMass();
            return;
        }
        if (ren.deleteBodyAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            if (bi >= 0) {
                try {
                    sim->removeBody(static_cast<std::size_t>(bi));
                    if (static_cast<std::size_t>(bi) < vLaunch.size()) {
                        vLaunch.erase(vLaunch.begin() + bi);
                    }
                    ren.clearTrails();
                    ren.record(*sim);
                    bi = -1;
                    bi7 = -1;
                    ir.valid = false;
                    isMi = false;
                    mi.clear();
                    msg = "Тело удалено";
                } catch (const std::exception&) {
                    msg = "Не удалось удалить тело";
                }
            }
            return;
        }
        int g = ren.groupAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y));
        if (g >= 0) {
            if (k1 >= 0 && bodyOption(k1).g == g) {
                k1 = -1;
            }
            ren.toggleGroup(g);
            msg.clear();
            return;
        }
        int kNew = ren.bodyItemAt(static_cast<int>(mouse.x),
                                  static_cast<int>(mouse.y));
        if (kNew >= 0) {
            k1 = kNew;
            msg.clear();
            return;
        }
        int b = ren.bodyAt(static_cast<int>(mouse.x),
                                     static_cast<int>(mouse.y), *sim);
        if (b >= 0) {
            bi = b;
            bi7 = -1;
            ir.valid = false;
            mi.clear();
            isMi = false;
            msg.clear();
            return;
        }
        if (ren.screenToWorld(static_cast<int>(mouse.x), static_cast<int>(mouse.y),
                                    p0)) {
            if (k1 < 0) {
                msg = "Сначала выберите тело слева";
            } else {
                isPlace = true;
                x0 = static_cast<int>(mouse.x);
                y0 = static_cast<int>(mouse.y);
                msg.clear();
            }
        }
    }
    if (isPlace && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        isPlace = false;
        try {
            VectorND v = ren.velocityFromDrag(
                x0, y0, static_cast<int>(mouse.x),
                static_cast<int>(mouse.y));
            std::size_t previousCount = sim->bodyCount();
            placeBody(k1, p0, v);
            if (sim->bodyCount() <= previousCount) {
                msg = "Тела объединились";
                bi = -1;
                bi7 = -1;
                ir.valid = false;
            } else {
                bi = static_cast<int>(sim->bodyCount() - 1);
                bi7 = -1;
                ir.valid = false;
                mi.clear();
                msg.clear();
            }
        } catch (const std::exception&) {
            msg = "Не удалось разместить тело";
        }
    }
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        if (mouse.x < 190 && mouse.y >= 64 && mouse.y < GetScreenHeight() - 150) {
            ren.scrollGroups(wheel);
        } else {
            double next = ren.scale() * (wheel > 0.0f ? 1.1 : 1.0 / 1.1);
            if (next >= 0.1 && next <= 5.0) ren.setScale(next);
        }
    }
}

void AppController::handleMovement() {
    double fw = 0.0;
    double rt = 0.0;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) fw += 1.0;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) fw -= 1.0;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) rt += 1.0;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) rt -= 1.0;
    double mul = 1.0;
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) mul = 3.0;
    ren.moveCamera(fw, rt, GetFrameTime(), mul);
}

void AppController::run(int frameLimit) {
    if (frameLimit < 0) {
        throw std::invalid_argument("Количество кадров не может быть отрицательным");
    }
    bool ownsWindow = !IsWindowReady();
    if (ownsWindow) {
        SetTraceLogLevel(LOG_NONE);
        InitWindow(1600, 900, "Симулятор небесных тел");
    }
    if (!IsWindowReady()) {
        throw std::runtime_error("Не удалось создать окно");
    }
    if (ownsWindow) Theme::loadFont();
    SetTargetFPS(30);
    int frame = 0;
    try {
        while (isRun && !WindowShouldClose() &&
               (frameLimit == 0 || frame < frameLimit)) {
            if (frameLimit == 0) {
                if (isMi) handleMassInput();
                else {
                    int key = GetKeyPressed();
                    while (key != 0) {
                    if (isObs) {
                        if (key == KEY_ESCAPE) toggleObserverMode();
                        if (key == KEY_Q) handleKey('q');
                        key = GetKeyPressed();
                        continue;
                    }
                    switch (key) {
                    case KEY_P: handleKey(' '); break;
                    case KEY_SPACE: handleKey(' '); break;
                    case KEY_R: handleKey('r'); break;
                    case KEY_ONE: handleKey('1'); break;
                    case KEY_TWO: handleKey('2'); break;
                    case KEY_THREE: handleKey('3'); break;
                    case KEY_EQUAL: case KEY_KP_ADD: handleKey('+'); break;
                    case KEY_MINUS: case KEY_KP_SUBTRACT: handleKey('-'); break;
                    case KEY_Q: handleKey('q'); break;
                    case KEY_ESCAPE: handleKey(27); break;
                    default: break;
                    }
                    key = GetKeyPressed();
                    }
                }
                handleMouse();
                handleMovement();
            }
            if (!isRun) break;
            refreshIntegrationReadout();
            ren.draw(*sim, mn, isPause, k1,
                           isObs, msg.c_str(),
                           isPlace ? &p0 : nullptr, GetMousePosition(),
                           bi, mi.c_str(), isMi,
                           &vLaunch, ts, &ir);
            if (!isPause && sim->bodyCount() > 0) {
                try {
                    sb += 5.0 * ts;
                    int steps = static_cast<int>(sb + 1e-9);
                    sb -= steps;
                    for (int step = 0; step < steps; ++step) {
                        std::size_t previousCount = sim->bodyCount();
                        sim->step();
                        if (sim->bodyCount() < previousCount) {
                            ren.clearTrails();
                            vLaunch.assign(sim->bodyCount(),
                                                     VectorND(sim->dimension()));
                            bi = -1;
                            bi7 = -1;
                            ir.valid = false;
                            isMi = false;
                            msg = "Тела объединились";
                        }
                    }
                    ren.record(*sim);
                    refreshIntegrationReadout();
                } catch (const std::exception&) {
                    isPause = true;
                    msg = "Расчёт остановлен: проверьте параметры тел";
                }
            }
            ++frame;
        }
    } catch (...) {
        if (ownsWindow) { Theme::unloadFont(); CloseWindow(); }
        throw;
    }
    if (ownsWindow) { Theme::unloadFont(); CloseWindow(); }
}
