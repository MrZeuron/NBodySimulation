#pragma once

#include "../domain/VectorND.h"
#include <vector>

enum class DrawingTool { Select, Pencil, Ruler, Circle, Ellipse, Protractor, Eraser };

// Все точки находятся в координатах физической сцены, без зависимости от raylib.
struct Construction {
    DrawingTool tool = DrawingTool::Pencil;
    std::vector<VectorND> ps;
    std::vector<VectorND> outline(int segments = 120) const;
    double angle() const;
    double minorRadius() const;
    double distanceTo(const VectorND& p) const;
    bool valid() const;
};

class DrawingBoard {
public:
    static constexpr std::size_t MAX_DRAWINGS = 512;
    static constexpr std::size_t MAX_POINTS = 60000;
    const std::vector<Construction>& items() const { return ds; }
    void add(const Construction& d);
    bool eraseAt(const VectorND& p, double tolerance);
    void undo();
    void clear();
    void restore(const std::vector<Construction>& drawings);

private:
    struct Action {
        enum Kind { Add, Erase, Clear } kind;
        std::size_t ix;
        std::vector<Construction> ds;
    };
    std::vector<Construction> ds;
    std::vector<Action> history;
    void remember(Action action);
};
