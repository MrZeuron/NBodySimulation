#pragma once

#include "../simulation/Simulation.h"
#include <raylib.h>
#include <vector>

struct IntegrationReadout {
    bool valid = false;
    double interval = 0.0;
    double displacement = 0.0;
    double speedChange = 0.0;
    double acceleration = 0.0;
};

class Renderer {
public:
    Renderer();
    void setScale(double scale);
    double scale() const;
    void rotateCamera(double horizontal, double vertical);
    void moveCamera(double forward, double right, double up, double seconds,
                    std::size_t dimension, double speedMultiplier = 1.0);
    VectorND velocityFromDrag(int startX, int startY, int endX, int endY,
                              std::size_t dimension, double placementDistance,
                              bool placementPlane = false) const;
    void clearTrails();
    void record(const Simulation& simulation);
    int groupAt(int x, int y) const;
    int bodyItemAt(int x, int y) const;
    void toggleGroup(int group);
    void scrollGroups(float wheel);
    bool timeScaleAt(int x, int y, double& fraction) const;
    int integratorAt(int x, int y, std::size_t dimension) const;
    bool exitButtonAt(int x, int y) const;
    bool menuButtonAt(int x, int y) const;
    bool pauseButtonAt(int x, int y) const;
    bool resetButtonAt(int x, int y) const;
    bool massFieldAt(int x, int y) const;
    bool applyMassAt(int x, int y) const;
    bool deleteBodyAt(int x, int y) const;
    bool placementPlaneButtonAt(int x, int y) const;
    int bodyAt(int x, int y, const Simulation& simulation) const;
    bool screenToWorld(int x, int y, std::size_t dimension, double z,
                       bool placementPlane, VectorND& position) const;
    void draw(const Simulation& simulation, const char* methodName, bool paused,
              int selectedKind, double placementDistance,
              bool placementPlane, bool observerMode,
              const char* message, const VectorND* pendingPosition = nullptr,
              Vector2 dragEnd = {}, int selectedBody = -1,
              const char* massInput = "", bool editingMass = false,
              const std::vector<VectorND>* launchVelocities = nullptr,
              double timeScale = 1.0,
              const IntegrationReadout* readout = nullptr) const;

private:
    static const int panelWidth = 370;
    static const int groupWidth = 190;
    static const int topHeight = 64;
    static const int paletteHeight = 150;
    double scale_;
    double yaw_;
    double pitch_;
    Vector2 center2D_;
    Vector3 eye3D_;
    std::vector<std::vector<VectorND>> trails_;
    std::vector<bool> expandedGroups_;
    int catalogScroll_ = 0;

    int catalogContentHeight() const;
    int catalogMaxScroll() const;

    Camera2D camera2D() const;
    Camera3D camera3D() const;
    bool project(const VectorND& position, Vector2& screen) const;
    float bodyScreenRadius(const CelestialBody& body) const;
    void drawBackground(std::size_t dimension, bool placementPlane) const;
    void drawPlacementPlane() const;
    void drawTrails(std::size_t dimension) const;
    void drawBodies(const Simulation& simulation) const;
    void drawBodyLabels(const Simulation& simulation) const;
    void drawPlacementPreview(const VectorND* position, Vector2 dragEnd,
                              std::size_t dimension, double placementDistance,
                              bool placementPlane) const;
    void drawScreenArrow(Vector2 start, Vector2 end, Color color) const;
    void drawLaunchVectors(const Simulation& simulation,
                           const std::vector<VectorND>* velocities) const;
    void drawGroups(int selectedKind, bool observerMode) const;
    void drawControls(double timeScale, const char* methodName,
                      std::size_t dimension, bool placementPlane,
                      bool observerMode) const;
    void drawObjectPanel(const Simulation& simulation, int selectedBody,
                         const char* massInput, bool editingMass,
                         bool observerMode,
                         const IntegrationReadout* readout) const;
    void drawLeftFooter(bool paused, bool observerMode) const;
    void drawInfo(const Simulation& simulation, const char* methodName,
                  bool paused, double placementDistance, bool placementPlane,
                  bool observerMode,
                  const char* message) const;
};
