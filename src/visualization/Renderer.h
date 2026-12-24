#pragma once

#include "../simulation/Simulation.h"
#include <raylib.h>
#include <vector>

class Laboratory;

class Renderer {
public:
    Renderer();
    void setLaboratory(Laboratory* laboratory) { lab = laboratory; }
    Camera2D viewCamera() const { return camera2D(); }
    void setScale(double scale);
    double scale() const;
    void resetCamera();
    void focusScene(const Simulation& sim);
    void moveCamera(double fw, double rt, double s, double sm = 1.0);
    VectorND velocityFromDrag(int startX, int startY, int endX, int endY) const;
    void clearTrails();
    void record(const Simulation& sim);
    int groupAt(int x, int y) const;
    int bodyItemAt(int x, int y) const;
    void toggleGroup(int g);
    void scrollGroups(float wheel);
    void scrollObjectPanel(float wheel);
    bool timeScaleAt(int x, int y, double& fraction) const;
    int integratorAt(int x, int y) const;
    bool exitButtonAt(int x, int y) const;
    bool menuButtonAt(int x, int y) const;
    bool saveButtonAt(int x, int y) const;
    bool pauseButtonAt(int x, int y) const;
    bool resetButtonAt(int x, int y) const;
    bool massFieldAt(int x, int y) const;
    bool applyMassAt(int x, int y) const;
    bool deleteBodyAt(int x, int y) const;
    int bodyAt(int x, int y, const Simulation& sim) const;
    bool screenToWorld(int x, int y, VectorND& p) const;
    void draw(const Simulation& sim, const char* mn, bool isPause,
              int k, bool isObs,
              const char* message, const VectorND* pendingPosition = nullptr,
              Vector2 dragEnd = {}, int bi = -1,
              const char* mi = "", bool isMi = false,
              const std::vector<VectorND>* launchVelocities = nullptr,
              double timeScale = 1.0,
              const IntegrationReadout* readout = nullptr,
              const char* sceneName = nullptr);

private:
    Laboratory* lab = nullptr;
    static const int PANEL_W = 370;
    static const int GROUP_W = 190;
    static const int TOP_H = 64;
    static const int PALETTE_H = 150;
    double sc;
    Vector2 c2;
    std::vector<std::vector<VectorND>> tr;
    std::size_t trailFrame = 0, trailStride = 1;
    std::vector<bool> eg;
    int cs = 0;
    int ps = 0;
    int ph = 0;
    int pb = -1;

    int catalogcontentHeight() const;
    int catalogMaxScroll() const;

    Camera2D camera2D() const;
    bool project(const VectorND& p, Vector2& screen) const;
    float bodyScreenRadius(const CelestialBody& b) const;
    void drawBackground() const;
    void drawTrails() const;
    void drawBodies(const Simulation& sim) const;
    void drawBodyLabels(const Simulation& sim) const;
    void drawPlacementPreview(const VectorND* p, Vector2 dragEnd) const;
    void drawScreenArrow(Vector2 st, Vector2 end, Color col) const;
    void drawLaunchVectors(const Simulation& sim,
                           const std::vector<VectorND>* velocities) const;
    void drawGroups(int k1, bool isObs) const;
    void drawControls(double timeScale, const char* mn,
                      bool isObs) const;
    void drawObjectPanel(const Simulation& sim, int bi,
                         const char* mi, bool isMi,
                         bool isObs,
                         const IntegrationReadout* readout);
    void drawLeftFooter(bool isPause, bool isObs, bool isStart) const;
    void drawInfo(const Simulation& sim, const char* mn,
                  bool isPause,
                  bool isObs,
                  const char* message) const;
};
