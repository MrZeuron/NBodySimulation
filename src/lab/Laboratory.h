#pragma once

#include "Construction.h"
#include "TextEditor.h"
#include "../simulation/Simulation.h"
#include <array>

class Renderer;

enum class LabPanel { None, Notebook, Reference, Parameters };
enum class LabCommand { None, ApplyParameters, CaptureInitial };

// Управляет учебными инструментами и их вводом. Не изменяет физический движок.
class Laboratory {
public:
    DrawingBoard board;
    TextEditor notes;
    LabCommand command = LabCommand::None;
    std::string message;
    bool handle(Renderer& ren, const Simulation& sim, int bi, bool observer);
    void draw(const Simulation& sim, int bi, bool observer) const;
    void drawScene(Camera2D camera) const;
    void restore(const std::vector<Construction>& ds, const std::string& text);
    bool coversProperties() const { return panel != LabPanel::None; }
    bool textFocused() const;
    bool blocksPhysics() const { return panel == LabPanel::Parameters; }
    void cancelDrawing();
    void parameters(double& m, VectorND& p, VectorND& v) const;

private:
    bool toolsTab = false;
    DrawingTool tool = DrawingTool::Select;
    LabPanel panel = LabPanel::None;
    Construction draft;
    bool dragging = false;
    bool secondStage = false;
    bool angleToBody = false;
    TextEditor expression;
    std::string result;
    std::array<TextEditor, 5> fields;
    bool polar = false;
    bool speedKmh = false;
    int editedBody = -1;
    int helpScroll = 0;
    int toolScroll = 0;
    int parameterScroll = 0;
    void openPanel(LabPanel next, const Simulation& sim, int bi);
    void fillParameters(const Simulation& sim, int bi);
    Rectangle fieldBounds(int ix) const;
    Rectangle noteBounds() const;
    Rectangle expressionBounds() const;
    void drawToolbar(bool observer) const;
    void drawPanel(const Simulation& sim, int bi, bool observer) const;
    bool handlePanel(const Simulation& sim, int bi, bool observer);
    void finishDrawing();
};
