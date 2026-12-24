#include "../src/lab/Construction.h"
#include "../src/lab/Calculator.h"
#include "../src/lab/TextEditor.h"
#include "../src/physics/Gravity2D.h"
#include "../src/integrators/VerletIntegrator.h"
#include "../src/simulation/Simulation.h"
#include "../src/visualization/NumberFormat.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
static VectorND point(double x, double y) {
    VectorND p(2); p[0] = x; p[1] = y; return p;
}

int main() {
    Construction ruler{DrawingTool::Ruler, {point(1, 2), point(4, 6)}};
    Construction circle{DrawingTool::Circle, {point(1, 2), point(6, 2)}};
    Construction ellipse{DrawingTool::Ellipse, {point(0, 0), point(3, 4), point(-2.4, 1.8)}};
    Construction angle{DrawingTool::Protractor, {point(0, 0), point(1, 0), point(0, 1)}};
    Construction pencil{DrawingTool::Pencil, {point(0, 0), point(1, 1), point(2, 0)}};
    for (const auto& d : {ruler, circle, ellipse, angle, pencil}) require(d.valid(), "valid drawing rejected");
    require((ruler.ps[1] - ruler.ps[0]).norm() == 5, "ruler measured the wrong model distance");
    require(std::abs(ellipse.minorRadius() - 3) < 1e-12 && std::abs(angle.angle() - 90) < 1e-12,
            "ellipse orientation or protractor angle is wrong");
    for (const auto& p : circle.outline()) require(std::abs((p - circle.ps[0]).norm() - 5) < 1e-12,
                                                 "circle changed radius");
    for (const auto& p : ellipse.outline()) {
        double x = p[0]*0.6 + p[1]*0.8, y = -p[0]*0.8 + p[1]*0.6;
        require(std::abs(x*x/25 + y*y/9 - 1) < 1e-12, "rotated ellipse is not an ellipse");
    }
    require(circle.distanceTo(point(1, 7)) < 1e-10 && ruler.distanceTo(point(2.5, 4)) < 1e-12,
            "eraser hit testing disagrees with visible geometry");
    DrawingBoard board;
    board.add(ruler); board.add(circle); board.add(ellipse); board.add(angle); board.add(pencil);
    require(board.eraseAt(point(1, 7), 0.1) && board.items().size() == 4, "eraser did not remove the hit drawing");
    board.undo(); require(board.items().size() == 5, "undo did not restore erased drawing");
    board.clear(); require(board.items().empty(), "clear failed");
    board.undo(); require(board.items().size() == 5, "clear is not undoable");
    board.undo(); require(board.items().size() == 4, "undo did not remove last construction");
    bool invalid = false;
    try { board.add({DrawingTool::Circle, {point(0, 0), point(0, 0)}}); }
    catch (const std::invalid_argument&) { invalid = true; }
    require(invalid && board.items().size() == 4, "degenerate shape altered drawings");

    require(std::abs(calculate("sqrt(0,2 * 1 / 5)") - 0.2) < 1e-12, "calculator cannot evaluate orbit arithmetic");
    require(calculate("-2^2 + 2^3^2") == 508 && calculate("2^-2") == 0.25, "power precedence is wrong");
    require(std::abs(calculate("sin(pi/2)+abs(-2)+cos(0)") - 4) < 1e-12, "calculator functions failed");
    for (const char* s : {"1/0", "sqrt(-1)", "1 +", "2 abc", "2^99999", "sqrt(4", ""}) {
        bool rejected = false;
        try { calculate(s); } catch (const std::exception&) { rejected = true; }
        require(rejected, "calculator accepted an invalid expression");
    }
    TextEditor text;
    text.set("Расчёт: 2+2");
    text.move(-1, false); text.backspace(); text.insert("3");
    require(text.text == "Расчёт: 232", "UTF-8 editing damaged text");
    text.selectAll(); require(text.selected() == text.text, "selection lost text");
    text.insert("Орбита\n"); text.backspace(); text.move(-1, true); text.remove();
    require(text.text == "Орбит", "UTF-8 selection/deletion is incorrect");

    Gravity2D gravity(0.2);
    VerletIntegrator method;
    std::vector<CelestialBody> bodies{CelestialBody(1, point(0, 0), point(0, 0)),
        CelestialBody(0.000003, point(10, 0), point(0, 0.1))};
    Simulation sim(bodies, gravity, method, 0.02), control(bodies, gravity, method, 0.02);
    for (int ix = 0; ix < 100; ++ix) { sim.step(); control.step(); }
    require((sim.body(1).position() - control.body(1).position()).norm() == 0,
            "drawing board changed physical simulation");
    sim.setBodyParameters(1, 0.000005, point(12, 0), point(0, 0.12));
    require(sim.time() == 0 && sim.body(1).mass() == 0.000005, "new initial conditions were not applied");
    sim.step(); sim.reset();
    require(sim.body(1).position()[0] == 12 && sim.body(1).velocity()[1] == 0.12 && board.items().size() == 4,
            "reset lost edited initial conditions or independent constructions");
    double m = sim.body(1).mass();
    invalid = false;
    try { sim.setBodyParameters(1, 2, point(0, 0), point(1, 1)); }
    catch (const std::exception&) { invalid = true; }
    require(invalid && sim.body(1).mass() == m && sim.body(1).position()[0] == 12,
            "rejected parameter edit partially changed simulation");
    sim.step(); VectorND p = sim.body(1).position(); sim.captureInitialState(); sim.step(); sim.reset();
    require((sim.body(1).position() - p).norm() == 0 && sim.time() == 0, "checkpoint/reset failed");
    double normalizedG = 6.67430e-11 * (DisplayUnits::tonnesPerMassUnit * 1000) *
        std::pow(DisplayUnits::secondsPerTimeUnit, 2) / std::pow(DisplayUnits::metersPerLengthUnit, 3);
    require(std::abs(normalizedG - 0.2) < 1e-12, "display units disagree with the physical gravitational constant");
    for (double mass : {0.000003, 1.0, 8.0, 0.0000000000000000000000000000005}) {
        double tonnes = mass * DisplayUnits::tonnesPerMassUnit;
        require(std::abs(parseReadableNumber(editableNumber(tonnes)) / tonnes - 1) < 1e-10,
                "unchanged mass input loses precision");
    }
    std::cout << "Laboratory tests passed\n";
}
