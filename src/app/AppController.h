#pragma once

#include "../integrators/EulerIntegrator.h"
#include "../integrators/RK4Integrator.h"
#include "../integrators/VerletIntegrator.h"
#include "../physics/Gravity3D.h"
#include "../physics/Gravity2D.h"
#include "../domain/BodyCatalog.h"
#include "../visualization/Renderer.h"
#include <string>
#include <vector>

class AppController {
public:
    explicit AppController(std::size_t dimension);
    void run(int frameLimit = 0);
    void handleKey(char key);
    void placeBody(int kind, const VectorND& position);
    void placeBody(int kind, const VectorND& position, const VectorND& velocity);
    const Simulation& simulation() const;
    bool exitRequested() const;

private:
    Gravity2D gravity2_;
    Gravity3D gravity3_;
    EulerIntegrator euler_;
    RK4Integrator rk4_;
    VerletIntegrator verlet_;
    const Integrator* selectedIntegrator_;
    const char* methodName_;
    std::unique_ptr<Simulation> simulation_;
    Renderer renderer_;
    int selectedKind_;
    int selectedBody_;
    double placementDistance_;
    bool placementPlane_;
    bool placing_;
    bool observerMode_;
    bool skipObserverMouseDelta_;
    std::vector<VectorND> launchVelocities_;
    VectorND pendingPosition_;
    int dragStartX_;
    int dragStartY_;
    std::string message_;
    std::string massInput_;
    bool editingMass_;
    bool paused_;
    double timeScale_ = 1.0;
    double stepBudget_ = 0.0;
    bool draggingTimeScale_ = false;
    IntegrationReadout integrationReadout_;
    int sampledBody_ = -1;
    double sampledTime_ = 0.0;
    double sampledWallTime_ = 0.0;
    VectorND sampledPosition_;
    VectorND sampledVelocity_;
    bool running_;
    bool exitRequested_;

    void handleMouse();
    void handleMovement();
    void handleMassInput();
    void applyMass();
    void toggleObserverMode();
    void refreshIntegrationReadout();
};
