#pragma once

#include "../integrators/EulerIntegrator.h"
#include "../integrators/RK4Integrator.h"
#include "../integrators/VerletIntegrator.h"
#include "../physics/Gravity2D.h"
#include "../domain/BodyCatalog.h"
#include "../visualization/Renderer.h"
#include "SceneLibrary.h"
#include <string>
#include <vector>

class AppController {
public:
    AppController();
    explicit AppController(const SceneData& scene);
    void run(int frameLimit = 0);
    void handleKey(char key);
    void placeBody(int k, const VectorND& p);
    void placeBody(int k, const VectorND& p, const VectorND& v);
    const Simulation& simulation() const;
    bool exitRequested() const;

private:
    Gravity2D g2;
    EulerIntegrator eul;
    RK4Integrator rk;
    VerletIntegrator ver;
    const Integrator* si;
    const char* mn;
    std::unique_ptr<Simulation> sim;
    Renderer ren;
    int k1;
    int bi;
    bool isPlace;
    bool isObs;
    std::vector<VectorND> vLaunch;
    VectorND p0;
    int x0;
    int y0;
    std::string msg;
    std::string mi;
    bool isMi;
    bool isPause;
    double ts = 1.0;
    double sb = 0.0;
    bool dragTs = false;
    IntegrationReadout ir;
    int bi7 = -1;
    double t7 = 0.0;
    double wt7 = 0.0;
    VectorND p7;
    VectorND v7;
    bool isRun;
    bool isExit;
    bool isSaving = false;
    std::string sceneName;

    void handleMouse();
    void handleMovement();
    void handleMassInput();
    void applyMass();
    void toggleObserverMode();
    void refreshIntegrationReadout();
    void handleSaveInput();
    void saveScene();
};
