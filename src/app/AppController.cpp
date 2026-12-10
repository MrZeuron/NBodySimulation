#include "AppController.h"
#include "../visualization/Theme.h"
#include "../visualization/NumberFormat.h"
#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

AppController::AppController(std::size_t dimension)
    : gravity2_(0.2),
      gravity3_(0.2), selectedIntegrator_(&verlet_),
      methodName_("Верле"), selectedKind_(-1), selectedBody_(-1),
      placementDistance_(18.0), placementPlane_(true), placing_(false),
      observerMode_(false), skipObserverMouseDelta_(false),
      pendingPosition_(dimension),
      dragStartX_(0), dragStartY_(0),
      editingMass_(false), paused_(false),
      sampledPosition_(dimension), sampledVelocity_(dimension),
      running_(true), exitRequested_(false) {
    if (dimension != 2 && dimension != 3) {
        throw std::invalid_argument("Выберите симуляцию 2D или 3D");
    }
    std::vector<const CelestialBody*> empty;
    const GravityModel* gravity = &gravity3_;
    if (dimension == 2) gravity = &gravity2_;
    simulation_ = std::make_unique<Simulation>(empty, *gravity, verlet_, 0.02);
}

const Simulation& AppController::simulation() const {
    return *simulation_;
}

bool AppController::exitRequested() const {
    return exitRequested_;
}

void AppController::placeBody(int kind, const VectorND& position) {
    placeBody(kind, position, VectorND(position.dimension()));
}

void AppController::placeBody(int kind, const VectorND& position,
                              const VectorND& velocity) {
    if (kind < 0 || kind >= bodyTypeCount()) {
        throw std::invalid_argument("Сначала выберите тело слева");
    }
    std::unique_ptr<CelestialBody> body = createBody(kind, position);
    body->setVelocity(velocity);
    std::size_t previousCount = simulation_->bodyCount();
    simulation_->addBody(*body);
    if (simulation_->bodyCount() > previousCount) {
        launchVelocities_.push_back(velocity);
    } else {
        launchVelocities_.assign(simulation_->bodyCount(), VectorND(simulation_->dimension()));
        renderer_.clearTrails();
    }
    renderer_.record(*simulation_);
}

void AppController::handleKey(char key) {
    switch (key) {
    case ' ':
        paused_ = !paused_;
        break;
    case 'r':
    case 'R':
        simulation_->reset();
        stepBudget_ = 0.0;
        sampledBody_ = -1;
        integrationReadout_.valid = false;
        renderer_.clearTrails();
        renderer_.record(*simulation_);
        launchVelocities_.clear();
        message_.clear();
        break;
    case '1':
        selectedIntegrator_ = &euler_;
        methodName_ = "Эйлер";
        sampledBody_ = -1;
        integrationReadout_.valid = false;
        break;
    case '2':
        selectedIntegrator_ = &rk4_;
        methodName_ = "Рунге-Кутта";
        sampledBody_ = -1;
        integrationReadout_.valid = false;
        break;
    case '3':
        selectedIntegrator_ = &verlet_;
        methodName_ = "Верле";
        sampledBody_ = -1;
        integrationReadout_.valid = false;
        break;
    case '+':
    case '=':
        if (renderer_.scale() * 1.1 <= 5.0) {
            renderer_.setScale(renderer_.scale() * 1.1);
        }
        break;
    case '-':
        if (renderer_.scale() / 1.1 >= 0.1) {
            renderer_.setScale(renderer_.scale() / 1.1);
        }
        break;
    case 'q':
    case 'Q':
        exitRequested_ = true;
        running_ = false;
        break;
    case 27:
        running_ = false;
        break;
    default:
        break;
    }
    simulation_->setIntegrator(*selectedIntegrator_);
}

void AppController::applyMass() {
    if (selectedBody_ < 0 || static_cast<std::size_t>(selectedBody_) >= simulation_->bodyCount()) return;
    try {
        double tonnes = parseReadableNumber(massInput_);
        double mass = tonnes / DisplayUnits::tonnesPerMassUnit;
        if (!std::isfinite(mass) || mass <= 0.0) {
            throw std::invalid_argument("Invalid mass");
        }
        simulation_->setBodyMass(static_cast<std::size_t>(selectedBody_), mass);
        sampledBody_ = -1;
        integrationReadout_.valid = false;
        renderer_.clearTrails();
        renderer_.record(*simulation_);
        massInput_.clear();
        editingMass_ = false;
        message_ = "Масса изменена";
    } catch (const std::exception&) {
        message_ = "Введите положительное число";
    }
}

void AppController::handleMassInput() {
    int character = GetCharPressed();
    while (character != 0) {
        if ((character >= '0' && character <= '9') || character == '.' ||
             character == ',' || character == ' ' || character == '+' ||
             (character >= 0x0400 && character <= 0x04FF)) {
            int bytes = 0;
            const char* letter = CodepointToUTF8(character, &bytes);
            if (massInput_.size() + bytes <= 64) massInput_.append(letter, bytes);
        }
        character = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !massInput_.empty()) {
        while (!massInput_.empty() &&
               (static_cast<unsigned char>(massInput_.back()) & 0xC0) == 0x80) {
            massInput_.pop_back();
        }
        if (!massInput_.empty()) massInput_.pop_back();
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) applyMass();
    if (IsKeyPressed(KEY_ESCAPE)) editingMass_ = false;
    while (GetKeyPressed() != 0) {}
}

void AppController::toggleObserverMode() {
    observerMode_ = !observerMode_;
    skipObserverMouseDelta_ = observerMode_;
    placing_ = false;
    editingMass_ = false;
    message_.clear();
    if (simulation_->dimension() == 3) {
        if (observerMode_) DisableCursor();
        else EnableCursor();
    }
}

void AppController::refreshIntegrationReadout() {
    if (selectedBody_ < 0 || static_cast<std::size_t>(selectedBody_) >= simulation_->bodyCount()) {
        sampledBody_ = -1;
        integrationReadout_.valid = false;
        return;
    }
    const CelestialBody& body = simulation_->body(static_cast<std::size_t>(selectedBody_));
    if (sampledBody_ != selectedBody_ || simulation_->time() < sampledTime_) {
        sampledBody_ = selectedBody_;
        sampledTime_ = simulation_->time();
        sampledWallTime_ = GetTime();
        sampledPosition_ = body.position();
        sampledVelocity_ = body.velocity();
        integrationReadout_.valid = false;
        return;
    }
    double interval = simulation_->time() - sampledTime_;
    if (GetTime() - sampledWallTime_ < 0.5 || interval <= 0.0) return;
    integrationReadout_.interval = interval;
    integrationReadout_.displacement = (body.position() - sampledPosition_).norm();
    integrationReadout_.speedChange = body.velocity().norm() - sampledVelocity_.norm();
    integrationReadout_.acceleration = (body.velocity() - sampledVelocity_).norm() / interval;
    integrationReadout_.valid = true;
    sampledTime_ = simulation_->time();
    sampledWallTime_ = GetTime();
    sampledPosition_ = body.position();
    sampledVelocity_ = body.velocity();
}

void AppController::handleMouse() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        toggleObserverMode();
        return;
    }
    Vector2 mouse = GetMousePosition();
    if (observerMode_) {
        if (simulation_->dimension() == 3) {
            Vector2 movement = GetMouseDelta();
            if (skipObserverMouseDelta_) skipObserverMouseDelta_ = false;
            else renderer_.rotateCamera(-movement.x * 0.008, movement.y * 0.008);
        }
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            double next = renderer_.scale() * (wheel > 0.0f ? 1.1 : 1.0 / 1.1);
            if (next >= 0.1 && next <= 5.0) renderer_.setScale(next);
        }
        return;
    }
    if (draggingTimeScale_) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            double fraction = 0.0;
            int sliderY = GetScreenHeight() - 150 + 61;
            int sliderX = std::clamp(static_cast<int>(mouse.x), 222,
                                     GetScreenWidth() - 370 - 32);
            if (renderer_.timeScaleAt(sliderX, sliderY, fraction)) {
                timeScale_ = std::round((0.1 + 3.9 * fraction) * 10.0) / 10.0;
            }
        } else {
            draggingTimeScale_ = false;
        }
        return;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        double fraction = 0.0;
        if (renderer_.timeScaleAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y), fraction)) {
            timeScale_ = std::round((0.1 + 3.9 * fraction) * 10.0) / 10.0;
            draggingTimeScale_ = true;
            return;
        }
        int method = renderer_.integratorAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y),
                                           simulation_->dimension());
        if (method >= 0) {
            handleKey(static_cast<char>('1' + method));
            return;
        }
        if (simulation_->dimension() == 3 &&
            renderer_.placementPlaneButtonAt(static_cast<int>(mouse.x),
                                             static_cast<int>(mouse.y))) {
            placementPlane_ = !placementPlane_;
            placing_ = false;
            return;
        }
        if (renderer_.exitButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            exitRequested_ = true;
            running_ = false;
            return;
        }
        if (renderer_.menuButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            running_ = false;
            return;
        }
        if (renderer_.pauseButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            handleKey(' ');
            return;
        }
        if (renderer_.resetButtonAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            handleKey('r');
            selectedBody_ = -1;
            editingMass_ = false;
            return;
        }
        if (renderer_.massFieldAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            if (selectedBody_ >= 0) editingMass_ = true;
            return;
        }
        if (renderer_.applyMassAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            applyMass();
            return;
        }
        if (renderer_.deleteBodyAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y))) {
            if (selectedBody_ >= 0) {
                try {
                    simulation_->removeBody(static_cast<std::size_t>(selectedBody_));
                    if (static_cast<std::size_t>(selectedBody_) < launchVelocities_.size()) {
                        launchVelocities_.erase(launchVelocities_.begin() + selectedBody_);
                    }
                    renderer_.clearTrails();
                    renderer_.record(*simulation_);
                    selectedBody_ = -1;
                    sampledBody_ = -1;
                    integrationReadout_.valid = false;
                    editingMass_ = false;
                    massInput_.clear();
                    message_ = "Тело удалено";
                } catch (const std::exception&) {
                    message_ = "Не удалось удалить тело";
                }
            }
            return;
        }
        int group = renderer_.groupAt(static_cast<int>(mouse.x), static_cast<int>(mouse.y));
        if (group >= 0) {
            if (selectedKind_ >= 0 && bodyOption(selectedKind_).group == group) {
                selectedKind_ = -1;
            }
            renderer_.toggleGroup(group);
            message_.clear();
            return;
        }
        int kind = renderer_.bodyItemAt(static_cast<int>(mouse.x),
                                       static_cast<int>(mouse.y));
        if (kind >= 0) {
            selectedKind_ = kind;
            message_.clear();
            return;
        }
        int body = renderer_.bodyAt(static_cast<int>(mouse.x),
                                     static_cast<int>(mouse.y), *simulation_);
        if (body >= 0) {
            selectedBody_ = body;
            sampledBody_ = -1;
            integrationReadout_.valid = false;
            massInput_.clear();
            editingMass_ = false;
            message_.clear();
            return;
        }
        if (renderer_.screenToWorld(static_cast<int>(mouse.x), static_cast<int>(mouse.y),
                                    simulation_->dimension(), placementDistance_,
                                    placementPlane_,
                                    pendingPosition_)) {
            if (selectedKind_ < 0) {
                message_ = "Сначала выберите тело слева";
            } else {
                placing_ = true;
                dragStartX_ = static_cast<int>(mouse.x);
                dragStartY_ = static_cast<int>(mouse.y);
                message_.clear();
            }
        }
    }
    if (placing_ && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        placing_ = false;
        try {
            VectorND velocity = renderer_.velocityFromDrag(
                dragStartX_, dragStartY_, static_cast<int>(mouse.x),
                static_cast<int>(mouse.y), simulation_->dimension(),
                placementDistance_, placementPlane_);
            std::size_t previousCount = simulation_->bodyCount();
            placeBody(selectedKind_, pendingPosition_, velocity);
            if (simulation_->bodyCount() <= previousCount) {
                message_ = "Тела объединились";
                selectedBody_ = -1;
                sampledBody_ = -1;
                integrationReadout_.valid = false;
            } else {
                selectedBody_ = static_cast<int>(simulation_->bodyCount() - 1);
                sampledBody_ = -1;
                integrationReadout_.valid = false;
                massInput_.clear();
                message_.clear();
            }
        } catch (const std::exception&) {
            message_ = "Не удалось разместить тело";
        }
    }
    if (simulation_->dimension() == 3 && IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        Vector2 movement = GetMouseDelta();
        renderer_.rotateCamera(-movement.x * 0.008, movement.y * 0.008);
    }
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        if (mouse.x < 190 && mouse.y >= 64 && mouse.y < GetScreenHeight() - 150) {
            renderer_.scrollGroups(wheel);
        } else {
            double next = renderer_.scale() * (wheel > 0.0f ? 1.1 : 1.0 / 1.1);
            if (next >= 0.1 && next <= 5.0) renderer_.setScale(next);
        }
    }
}

void AppController::handleMovement() {
    double forward = 0.0;
    double right = 0.0;
    double vertical = 0.0;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) forward += 1.0;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) forward -= 1.0;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) right += 1.0;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) right -= 1.0;
    if (simulation_->dimension() == 3) {
        if (IsKeyDown(KEY_SPACE)) vertical += 1.0;
        if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) vertical -= 1.0;
    }
    double multiplier = 1.0;
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) multiplier = 3.0;
    renderer_.moveCamera(forward, right, vertical, GetFrameTime(),
                         simulation_->dimension(), multiplier);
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
        while (running_ && !WindowShouldClose() &&
               (frameLimit == 0 || frame < frameLimit)) {
            if (frameLimit == 0) {
                if (editingMass_) handleMassInput();
                else {
                    int key = GetKeyPressed();
                    while (key != 0) {
                    if (observerMode_) {
                        if (key == KEY_ESCAPE) toggleObserverMode();
                        if (key == KEY_Q) handleKey('q');
                        key = GetKeyPressed();
                        continue;
                    }
                    switch (key) {
                    case KEY_P: handleKey(' '); break;
                    case KEY_SPACE:
                        if (simulation_->dimension() == 2) handleKey(' ');
                        break;
                    case KEY_R: handleKey('r'); break;
                    case KEY_ONE: handleKey('1'); break;
                    case KEY_TWO: handleKey('2'); break;
                    case KEY_THREE: handleKey('3'); break;
                    case KEY_EQUAL: case KEY_KP_ADD: handleKey('+'); break;
                    case KEY_MINUS: case KEY_KP_SUBTRACT: handleKey('-'); break;
                    case KEY_Q: handleKey('q'); break;
                    case KEY_G:
                        if (simulation_->dimension() == 3) placementPlane_ = !placementPlane_;
                        break;
                    case KEY_ESCAPE: handleKey(27); break;
                    case KEY_PAGE_UP:
                        if (simulation_->dimension() == 3 && !placementPlane_ && placementDistance_ < 80.0)
                            placementDistance_ += 2.0;
                        break;
                    case KEY_PAGE_DOWN:
                        if (simulation_->dimension() == 3 && !placementPlane_ && placementDistance_ > 4.0)
                            placementDistance_ -= 2.0;
                        break;
                    default: break;
                    }
                    key = GetKeyPressed();
                    }
                }
                handleMouse();
                handleMovement();
            }
            if (!running_) break;
            refreshIntegrationReadout();
            renderer_.draw(*simulation_, methodName_, paused_, selectedKind_,
                           placementDistance_, placementPlane_, observerMode_, message_.c_str(),
                           placing_ ? &pendingPosition_ : nullptr, GetMousePosition(),
                           selectedBody_, massInput_.c_str(), editingMass_,
                           &launchVelocities_, timeScale_, &integrationReadout_);
            if (!paused_ && simulation_->bodyCount() > 0) {
                try {
                    stepBudget_ += 5.0 * timeScale_;
                    int steps = static_cast<int>(stepBudget_ + 1e-9);
                    stepBudget_ -= steps;
                    for (int step = 0; step < steps; ++step) {
                        std::size_t previousCount = simulation_->bodyCount();
                        simulation_->step();
                        if (simulation_->bodyCount() < previousCount) {
                            renderer_.clearTrails();
                            launchVelocities_.assign(simulation_->bodyCount(),
                                                     VectorND(simulation_->dimension()));
                            selectedBody_ = -1;
                            sampledBody_ = -1;
                            integrationReadout_.valid = false;
                            editingMass_ = false;
                            message_ = "Тела объединились";
                        }
                    }
                    renderer_.record(*simulation_);
                    refreshIntegrationReadout();
                } catch (const std::exception&) {
                    paused_ = true;
                    message_ = "Расчёт остановлен: проверьте параметры тел";
                }
            }
            ++frame;
        }
    } catch (...) {
        if (observerMode_ && simulation_->dimension() == 3) EnableCursor();
        if (ownsWindow) { Theme::unloadFont(); CloseWindow(); }
        throw;
    }
    if (observerMode_ && simulation_->dimension() == 3) EnableCursor();
    if (ownsWindow) { Theme::unloadFont(); CloseWindow(); }
}
