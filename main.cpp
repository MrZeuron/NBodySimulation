#include "src/app/AppController.h"
#include "src/visualization/Theme.h"
#include "src/visualization/ViewSettings.h"
#include <raylib.h>
#include <cctype>
#include <climits>
#include <exception>
#include <stdexcept>
#include <string>

bool parseInteger(const std::string& text, int maximum, int& res);
bool showMainMenu();
void showSettings();
void showError(const char* message);

int main(int argc, char* argv[]) {
    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_MAXIMIZED);
    InitWindow(1600, 900, "Симулятор небесных тел");
    if (!IsWindowReady()) return 1;
    SetWindowMinSize(1280, 720);
    Theme::loadFont();
    SetTargetFPS(30);

    int res = 0;
    try {
        int frames = 0;
        for (int i = 1; i < argc; ++i) {
            std::string argument = argv[i];
            if (argument == "--frames" && i + 1 < argc) {
                ++i;
                if (!parseInteger(argv[i], INT_MAX, frames) || frames == 0) {
                    throw std::invalid_argument("Количество кадров должно быть положительным числом");
                }
            } else if (argument == "--2d") {
                // Совместимость с прежними командами запуска.
            } else {
                throw std::invalid_argument("Неверные параметры запуска");
            }
        }

        if (frames > 0) {
            AppController app;
            app.run(frames);
        } else {
            while (showMainMenu()) {
                AppController app;
                app.run();
                if (app.exitRequested()) break;
            }
        }
    } catch (const std::exception&) {
        showError("Ошибка запуска или расчёта симуляции");
        res = 1;
    }
    Theme::unloadFont();
    CloseWindow();
    return res;
}

bool parseInteger(const std::string& text, int maximum, int& res) {
    std::size_t i = 0;
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
    if (i == text.size() || text[i] < '0' || text[i] > '9') return false;

    int val = 0;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9') {
        int digit = text[i] - '0';
        if (val > maximum / 10 || (val == maximum / 10 && digit > maximum % 10)) {
            return false;
        }
        val = val * 10 + digit;
        ++i;
    }
    while (i < text.size() && std::isspace(static_cast<unsigned char>(text[i]))) ++i;
    if (i != text.size()) return false;
    res = val;
    return true;
}

bool showMainMenu() {
    while (!WindowShouldClose()) {
        int centerX = GetScreenWidth() / 2;
        int centerY = GetScreenHeight() / 2;
        Rectangle st = {static_cast<float>(centerX - 160),
                           static_cast<float>(centerY - 55), 320, 62};
        Rectangle settings = {static_cast<float>(centerX - 160),
                              static_cast<float>(centerY + 27), 320, 62};
        Rectangle exit = {static_cast<float>(centerX - 160),
                          static_cast<float>(centerY + 109), 320, 62};
        BeginDrawing();
        ClearBackground(Theme::background);
        Theme::gothicBackdrop();
        DrawCircle(centerX + 310, centerY - 180, 215, Fade(Theme::accent, 0.012f));
        DrawCircleLines(centerX + 310, centerY - 180, 215, Fade(Theme::muted, 0.07f));
        Theme::eyeMark(centerX + 310, centerY - 180, 45.0f, Fade(Theme::accent, 0.42f));
        Theme::drawText("НЕБЕСНЫЕ ТЕЛА", centerX - 160, centerY - 200, 18, Theme::muted);
        Theme::drawText("СИМУЛЯТОР КОСМОСА", centerX - 160, centerY - 165, 30, Theme::text);
        Theme::drawText("Создайте систему и наблюдайте за ней.", centerX - 160,
                 centerY - 115, 17, Theme::muted);
        DrawLine(centerX - 160, centerY - 78, centerX + 160, centerY - 78, Theme::border);
        Theme::button(st, false, true);
        Theme::button(settings, false, true);
        Theme::button(exit, false, true);
        Theme::centeredText("НАЧАТЬ СИМУЛЯЦИЮ", st, 21, Theme::text);
        Theme::centeredText("НАСТРОЙКИ", settings, 20, Theme::text);
        Theme::centeredText("ВЫХОД", exit, 21, Theme::text);
        EndDrawing();

        // EndDrawing обновляет ввод: новый экран не получает щелчок со старого.
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, st)) return true;
            if (CheckCollisionPointRec(mouse, settings)) showSettings();
            if (CheckCollisionPointRec(mouse, exit)) return false;
        }
        if (IsKeyPressed(KEY_ENTER)) return true;
        if (IsKeyPressed(KEY_Q)) return false;
    }
    return false;
}

void showSettings() {
    while (!WindowShouldClose()) {
        int centerX = GetScreenWidth() / 2;
        int centerY = GetScreenHeight() / 2;
        Rectangle metersPerSecond = {static_cast<float>(centerX - 160),
                                     static_cast<float>(centerY - 145), 320, 50};
        Rectangle kilometersPerHour = {static_cast<float>(centerX - 160),
                                       static_cast<float>(centerY - 87), 320, 50};
        Rectangle grid2D = {static_cast<float>(centerX - 160),
                            static_cast<float>(centerY + 12), 320, 50};
        Rectangle back = {static_cast<float>(centerX - 160),
                          static_cast<float>(centerY + 95), 320, 50};
        BeginDrawing();
        ClearBackground(Theme::background);
        Theme::gothicBackdrop();
        DrawRectangleRounded({static_cast<float>(centerX - 190), static_cast<float>(centerY - 255),
                              380, 405}, 0.025f, 8, Fade(Theme::panel, 0.62f));
        DrawRectangleRoundedLinesEx({static_cast<float>(centerX - 190), static_cast<float>(centerY - 255),
                                     380, 405}, 0.025f, 8, 1.0f, Fade(Theme::border, 0.55f));
        Theme::eyeMark(centerX + 153, centerY - 220, 12.0f, Fade(Theme::accent, 0.65f));
        Theme::drawText("НАСТРОЙКИ",
                        centerX - 160, centerY - 230, 30, Theme::text);
        Theme::drawText("ЕДИНИЦЫ СКОРОСТИ",
                        centerX - 160, centerY - 177, 17, Theme::muted);
        Theme::drawText("СЕТКА ПРОСТРАНСТВА",
                        centerX - 160, centerY - 20, 17, Theme::muted);
        Theme::button(metersPerSecond, !ViewSettings::kilometersPerHour(), true);
        Theme::button(kilometersPerHour, ViewSettings::kilometersPerHour(), true);
        Theme::button(grid2D, ViewSettings::grid2D(), true);
        Theme::button(back, false, true);
        Theme::centeredText("МЕТРЫ В СЕКУНДУ (м/с)", metersPerSecond, 19, Theme::text);
        Theme::centeredText("КИЛОМЕТРЫ В ЧАС (км/ч)", kilometersPerHour, 19, Theme::text);
        Theme::centeredText(ViewSettings::grid2D() ? "СЕТКА 2D: ВКЛ" : "СЕТКА 2D: ВЫКЛ",
                            grid2D, 19, Theme::text);
        Theme::centeredText("НАЗАД", back, 20, Theme::text);
        EndDrawing();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, metersPerSecond)) ViewSettings::kilometersPerHour() = false;
            if (CheckCollisionPointRec(mouse, kilometersPerHour)) ViewSettings::kilometersPerHour() = true;
            if (CheckCollisionPointRec(mouse, grid2D)) ViewSettings::grid2D() = !ViewSettings::grid2D();
            if (CheckCollisionPointRec(mouse, back)) return;
        }
        if (IsKeyPressed(KEY_ESCAPE)) return;
    }
}

void showError(const char* message) {
    while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
        BeginDrawing();
        ClearBackground(Theme::background);
        Theme::drawText("СИМУЛЯЦИЯ ОСТАНОВЛЕНА", 60, 60, 32, Theme::active);
        Theme::drawText(message, 60, 125, 20, Theme::text);
        Theme::drawText("Нажмите Esc или закройте окно", 60, 190, 18, Theme::muted);
        EndDrawing();
    }
}
