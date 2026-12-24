#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "../src/lab/Laboratory.h"
#include "../src/visualization/Renderer.h"
#include "../src/visualization/Theme.h"
#include "../src/physics/Gravity2D.h"
#include "../src/integrators/VerletIntegrator.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

// Ввод передаётся тем же callbacks, что использует raylib. Системный курсор не трогаем.
class Fixture {
    GLFWwindow* window;
    GLFWcursorposfun cursor;
    GLFWmousebuttonfun mouse;
    GLFWkeyfun key;
    GLFWcharfun character;
    GLFWscrollfun wheel;
    Gravity2D gravity{0.2};
    VerletIntegrator method;
    int x = 0, y = 0;
public:
    Laboratory lab;
    Renderer ren;
    Simulation sim;
    LabCommand lastCommand = LabCommand::None;
    bool observer = false;
    Fixture() : sim(std::vector<const CelestialBody*>{}, gravity, method, 0.02) {
        VectorND p(2), v(2); p[0] = 8; v[1] = 0.1;
        sim.addBody(CelestialBody(1, VectorND(2), VectorND(2)));
        sim.addBody(CelestialBody(0.000003, p, v));
        window = glfwGetCurrentContext();
        cursor = glfwSetCursorPosCallback(window, nullptr); glfwSetCursorPosCallback(window, cursor);
        mouse = glfwSetMouseButtonCallback(window, nullptr); glfwSetMouseButtonCallback(window, mouse);
        key = glfwSetKeyCallback(window, nullptr); glfwSetKeyCallback(window, key);
        character = glfwSetCharCallback(window, nullptr); glfwSetCharCallback(window, character);
        wheel = glfwSetScrollCallback(window, nullptr); glfwSetScrollCallback(window, wheel);
        require(cursor && mouse && key && character && wheel, "raylib input callbacks are unavailable");
        ren.setLaboratory(&lab);
        frame();
    }
    void frame() {
        cursor(window, x, y);
        lab.handle(ren, sim, 1, observer);
        if (lab.command != LabCommand::None) lastCommand = lab.command;
        ren.draw(sim, "Верле", true, -1, observer, "", nullptr, {}, 1);
        while (GetKeyPressed() != 0) {}
    }
    void at(int px, int py) { x = px; y = py; cursor(window, x, y); }
    void click(int px, int py) {
        at(px, py); mouse(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS, 0); frame();
        mouse(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0); frame();
    }
    void drag(int ax, int ay, int bx, int by) {
        at(ax, ay); mouse(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS, 0); frame();
        at(bx, by); frame();
        mouse(window, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0); frame();
    }
    void tap(int code) {
        key(window, code, 0, GLFW_PRESS, 0); frame();
        key(window, code, 0, GLFW_RELEASE, 0); frame();
    }
    void selectAll() {
        chord(GLFW_KEY_A);
    }
    void chord(int code) {
        key(window, GLFW_KEY_LEFT_CONTROL, 0, GLFW_PRESS, 0);
        key(window, code, 0, GLFW_PRESS, GLFW_MOD_CONTROL); frame();
        key(window, code, 0, GLFW_RELEASE, 0);
        key(window, GLFW_KEY_LEFT_CONTROL, 0, GLFW_RELEASE, 0); frame();
    }
    void type(const std::u32string& value) {
        for (char32_t ch : value) character(window, static_cast<unsigned int>(ch));
        frame();
    }
    void scroll(int dy) { wheel(window, 0, dy); frame(); }
    void capture(const char* name) {
        if (std::getenv("SIM_CAPTURE")) { frame(); TakeScreenshot(name); }
    }
};

int main() {
    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "Laboratory UI test");
    Theme::loadFont();
    const char* oldClipboard = GetClipboardText();
    struct ClipboardGuard {
        std::string text;
        ~ClipboardGuard() { if (IsWindowReady()) SetClipboardText(text.c_str()); }
    } clipboard{oldClipboard ? oldClipboard : ""};
    {
        Fixture f;
        f.click(130, 85);
        f.click(70, 182); // Линейка.
        VectorND start(2), end(2);
        f.ren.screenToWorld(400, 230, start); f.ren.screenToWorld(460, 260, end);
        f.drag(400, 230, 460, 260);
        require(f.lab.board.items().size() == 1 &&
                (f.lab.board.items()[0].ps[0] - start).norm() < 1e-6 &&
                (f.lab.board.items()[0].ps[1] - end).norm() < 1e-6, "ruler gesture changed world coordinates");
        f.click(70, 153); f.drag(350, 260, 410, 290); // Карандаш.
        require(f.lab.board.items().size() == 2, "pencil gesture failed");
        f.click(70, 211); f.drag(450, 400, 500, 400); // Циркуль.
        require(f.lab.board.items().size() == 3, "circle gesture failed");
        f.click(70, 240); f.drag(500, 200, 600, 240); f.click(470, 290);
        require(f.lab.board.items().size() == 4 && f.lab.board.items().back().minorRadius() > 0,
                "two-stage ellipse gesture failed");
        f.click(70, 269); f.drag(350, 180, 400, 180); f.click(350, 230);
        require(f.lab.board.items().size() == 5 && std::abs(f.lab.board.items().back().angle() - 90) < 1e-8,
                "protractor gesture failed");
        f.click(70, 298); f.click(375, 180);
        require(f.lab.board.items().size() == 4, "eraser gesture failed");
        f.click(50, 333); require(f.lab.board.items().size() == 5, "undo button failed");
        f.click(130, 333); require(f.lab.board.items().empty(), "clear button failed");
        f.click(50, 333); require(f.lab.board.items().size() == 5, "clear undo button failed");
        f.observer = true; f.click(130, 333); f.drag(400, 220, 500, 220);
        require(f.lab.board.items().size() == 5, "observer modified constructions");
        f.observer = false;
        f.click(70, 469); f.click(550, 317);
        require(f.lab.board.items().size() == 6 && std::abs(f.lab.board.items().back().angle() - 90) < 1e-8,
                "velocity-to-center angle measurement failed");
        auto p = f.lab.board.items()[0].ps[0];
        f.ren.moveCamera(1, 1, 0.1); f.ren.setScale(2);
        f.frame(); require((f.lab.board.items()[0].ps[0] - p).norm() == 0, "camera moved construction coordinates");
        f.ren.resetCamera();
        f.tap(GLFW_KEY_B);
        require(f.lab.coversProperties(), "notebook hotkey failed");
        f.click(970, 190); f.type(U"Расчёт: 2+2");
        require(f.lab.notes.text == "Расчёт: 2+2", "notebook lost Cyrillic input");
        f.selectAll(); f.chord(GLFW_KEY_C);
        require(std::string(GetClipboardText()) == f.lab.notes.text, "notebook copy failed");
        f.chord(GLFW_KEY_X); require(f.lab.notes.text.empty(), "notebook cut failed");
        f.chord(GLFW_KEY_V); require(f.lab.notes.text == "Расчёт: 2+2", "notebook paste failed");
        f.tap(GLFW_KEY_B); // При вводе буква B не должна закрывать блокнот.
        require(f.lab.coversProperties(), "typing a shortcut closed the notebook");
        f.click(1240, 90);
        f.tap(GLFW_KEY_B);
        require(f.lab.notes.text == "Расчёт: 2+2", "closing notebook lost notes");
        f.click(1000, 550); f.type(U"sqrt(0,2/5)"); f.tap(GLFW_KEY_ENTER);
        f.click(1080, 597);
        require(f.lab.notes.text.find("sqrt(0,2/5) = 0,2") != std::string::npos,
                "calculator did not append its result to notes");
        f.capture("laboratory-notebook.png");
        f.click(1240, 90);
        f.click(1190, 90);
        require(f.lab.blocksPhysics(), "parameter panel did not freeze experiment");
        f.click(980, 280); f.selectAll(); f.type(U"12.5");
        f.click(1180, 132);
        double mass = 0; VectorND pos(2), vel(2);
        f.lab.parameters(mass, pos, vel);
        require(pos[0] == 12.5 && std::abs(vel[1] - 0.1) < 1e-10 && std::abs(vel[0]) < 1e-10,
                "polar mode lost edits or changed velocity direction");
        f.click(1000, 132);
        f.click(1000, 540);
        require(f.lastCommand == LabCommand::ApplyParameters, "apply parameters button did not generate command");
        f.lab.parameters(mass, pos, vel);
        require(pos[0] == 12.5 && std::abs(vel[1] - 0.1) < 1e-10, "parameter fields changed units or input");
        f.capture("laboratory-parameters.png");
        SetWindowSize(960, 540); f.frame();
        f.at(800, 490); f.scroll(-10);
        f.lastCommand = LabCommand::None;
        f.click(780, 390);
        require(f.lastCommand == LabCommand::ApplyParameters, "compact panel apply button is unreachable");
        f.capture("laboratory-compact.png");
        f.click(925, 90); f.tap(GLFW_KEY_F1);
        require(f.lab.coversProperties(), "reference hotkey failed");
        f.at(800, 400); f.scroll(-20); f.capture("laboratory-reference.png");
        require(f.sim.time() == 0 && f.sim.bodyCount() == 2, "UI tools changed physical state");
    }
    SetClipboardText(clipboard.text.c_str());
    Theme::unloadFont();
    CloseWindow();
    std::cout << "Laboratory UI input and compact layout tests passed\n";
}
