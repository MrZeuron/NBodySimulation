#include "src/app/AppController.h"
#include "src/app/WindowSetup.h"
#include "src/visualization/Theme.h"
#include "src/visualization/ViewSettings.h"
#include <raylib.h>
#include <cctype>
#include <algorithm>
#include <climits>
#include <exception>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

bool parseInteger(const std::string& text, int maximum, int& res);
int showMainMenu();
std::optional<SceneData> showSceneLibrary();
void showSettings();
void showError(const char* message);

int main(int argc, char* argv[]) {
    SetTraceLogLevel(LOG_NONE);
    const WindowSize windowSize = WindowSetup::desktopSize();
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(windowSize.width, windowSize.height, "Симулятор небесных тел");
    if (!IsWindowReady()) {
        WindowSetup::showStartupError();
        return 1;
    }
    SetExitKey(KEY_NULL);
    SetWindowMinSize(std::min(960, windowSize.width),
                     std::min(540, windowSize.height));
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
            while (true) {
                int choice = showMainMenu();
                if (choice == 0) break;
                std::optional<SceneData> scene;
                if (choice == 2) {
                    scene = showSceneLibrary();
                    if (!scene) continue;
                }
                std::unique_ptr<AppController> app = scene
                    ? std::make_unique<AppController>(*scene)
                    : std::make_unique<AppController>();
                app->run();
                if (app->exitRequested()) break;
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

int showMainMenu() {
    while (!WindowShouldClose()) {
        int centerX = GetScreenWidth() / 2;
        int centerY = GetScreenHeight() / 2;
        Rectangle st = {static_cast<float>(centerX - 205),
                        static_cast<float>(centerY - 57), 410, 54};
        Rectangle scenes = {static_cast<float>(centerX - 205),
                            static_cast<float>(centerY + 11), 410, 54};
        Rectangle settings = {static_cast<float>(centerX - 205),
                              static_cast<float>(centerY + 79), 410, 54};
        Rectangle exit = {static_cast<float>(centerX - 205),
                          static_cast<float>(centerY + 147), 410, 54};
        BeginDrawing();
        ClearBackground(Theme::background);
        Theme::gothicBackdrop();
        DrawRectangleRounded({static_cast<float>(centerX - 240),
                              static_cast<float>(centerY - 240), 480, 480},
                             0.035f, 6, Fade(Theme::panel, 0.97f));
        DrawRectangleRoundedLinesEx({static_cast<float>(centerX - 240),
                                     static_cast<float>(centerY - 240), 480, 480},
                                    0.035f, 6, 1, Theme::border);
        DrawLine(centerX - 210, centerY - 207, centerX - 160, centerY - 207, Theme::accent);
        Theme::drawText("СИМУЛЯТОР", centerX - 205, centerY - 182, 32, Theme::text);
        Theme::drawText("НЕБЕСНЫХ ТЕЛ · 2D", centerX - 205, centerY - 137, 18, Theme::muted);
        Theme::eyeMark(centerX + 165, centerY - 154, 27.0f, Theme::accent);
        Theme::drawText("Создайте систему или откройте готовую сцену",
                        centerX - 205, centerY - 91, 15, Theme::muted);
        DrawLine(centerX - 205, centerY - 69, centerX + 205, centerY - 69, Theme::border);
        Theme::button(st, false, true);
        Theme::button(scenes, false, true);
        Theme::button(settings, false, true);
        Theme::button(exit, false, true);
        Theme::centeredText("НАЧАТЬ СИМУЛЯЦИЮ", st, 19, Theme::text);
        Theme::centeredText("ГОТОВЫЕ И МОИ СЦЕНЫ", scenes, 18, Theme::text);
        Theme::centeredText("НАСТРОЙКИ", settings, 18, Theme::text);
        Theme::centeredText("ВЫХОД", exit, 18, Theme::text);
        Theme::drawText("ENTER — начать · Q — выход", centerX - 205,
                        centerY + 210, 14, Theme::muted);
        EndDrawing();

        // EndDrawing обновляет ввод: новый экран не получает щелчок со старого.
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, st)) return 1;
            if (CheckCollisionPointRec(mouse, scenes)) return 2;
            if (CheckCollisionPointRec(mouse, settings)) showSettings();
            if (CheckCollisionPointRec(mouse, exit)) return 0;
        }
        if (IsKeyPressed(KEY_ENTER)) return 1;
        if (IsKeyPressed(KEY_Q)) return 0;
    }
    return 0;
}

std::optional<SceneData> showSceneLibrary() {
    const std::vector<SceneData> presets = SceneLibrary::presets();
    const std::vector<std::filesystem::path> files = SceneLibrary::savedFiles();
    std::vector<std::string> names;
    for (const auto& path : files) {
        try { names.push_back(SceneLibrary::load(path).n); }
        catch (const std::exception&) { names.push_back("Повреждённая сцена"); }
    }
    int page = 0;
    std::string message;
    while (!WindowShouldClose()) {
        int cx = GetScreenWidth() / 2;
        int cy = GetScreenHeight() / 2;
        bool compact = GetScreenHeight() < 660;
        int boxHeight = compact ? std::min(500, GetScreenHeight() - 24) : 640;
        int top = compact ? (GetScreenHeight() - boxHeight) / 2 : cy - 320;
        int presetTop = compact ? top + 116 : cy - 176;
        int savedTop = compact ? top + 282 : cy + 20;
        int rowStep = compact ? 42 : 51;
        int rowHeight = compact ? 36 : 44;
        int rowsPerPage = compact ? 2 : 3;
        int navTop = compact ? top + 382 : cy + 190;
        int backTop = compact ? top + 432 : cy + 248;
        int maxPage = files.empty() ? 0 : static_cast<int>((files.size() - 1) / rowsPerPage);
        page = std::min(page, maxPage);
        Rectangle back = {static_cast<float>(cx - 280), static_cast<float>(backTop), 560, 44};
        Rectangle prev = {static_cast<float>(cx - 280), static_cast<float>(navTop), 130, 42};
        Rectangle next = {static_cast<float>(cx + 150), static_cast<float>(navTop), 130, 42};
        BeginDrawing();
        ClearBackground(Theme::background);
        Theme::gothicBackdrop();
        Rectangle box = {static_cast<float>(cx - 310), static_cast<float>(top),
                         620, static_cast<float>(boxHeight)};
        DrawRectangleRounded(box, 0.03f, 6, Theme::panel);
        DrawRectangleRoundedLinesEx(box, 0.03f, 6, 1, Theme::border);
        Theme::drawText("СЦЕНЫ", cx - 280, compact ? top + 20 : cy - 288, 29, Theme::text);
        Theme::drawText("Выберите пример или сохранённый проект", cx - 280,
                        compact ? top + 56 : cy - 247, 15, Theme::muted);
        DrawLine(cx - 280, compact ? top + 82 : cy - 220,
                 cx + 280, compact ? top + 82 : cy - 220, Theme::border);
        Theme::drawText("ГОТОВЫЕ СЦЕНЫ", cx - 280,
                        compact ? top + 90 : cy - 205, 15, Theme::accent);
        for (int ix = 0; ix < static_cast<int>(presets.size()); ++ix) {
            Rectangle row = {static_cast<float>(cx - 280),
                             static_cast<float>(presetTop + ix * rowStep), 560,
                             static_cast<float>(rowHeight)};
            Theme::button(row, false, true);
            Theme::fitText(presets[ix].n.c_str(),
                           {row.x + 16, row.y + (compact ? 7.0f : 11.0f), 528, 24},
                           17, Theme::text);
        }
        Theme::drawText("МОИ ПРОЕКТЫ", cx - 280,
                        compact ? top + 262 : cy - 9, 15, Theme::accent);
        if (files.empty()) Theme::drawText("Сохранённых проектов пока нет", cx - 280,
                                           savedTop + 5, 16, Theme::muted);
        for (int ix = 0; ix < rowsPerPage &&
                         page * rowsPerPage + ix < static_cast<int>(files.size()); ++ix) {
            Rectangle row = {static_cast<float>(cx - 280),
                             static_cast<float>(savedTop + ix * rowStep), 560,
                             static_cast<float>(rowHeight)};
            Theme::button(row, false, true);
            Theme::fitText(names[page * rowsPerPage + ix].c_str(),
                           {row.x + 16, row.y + (compact ? 7.0f : 11.0f), 528, 24},
                           17, Theme::text);
        }
        Theme::button(prev, false, page > 0);
        Theme::button(next, false, (page + 1) * rowsPerPage < static_cast<int>(files.size()));
        Theme::centeredText("НАЗАД", prev, 15, Theme::text);
        Theme::centeredText("ДАЛЕЕ", next, 15, Theme::text);
        Theme::drawText(TextFormat("Страница %i", page + 1), cx - 58, navTop + 12, 14, Theme::muted);
        Theme::button(back, false, true);
        Theme::centeredText("В ГЛАВНОЕ МЕНЮ", back, 17, Theme::text);
        if (!message.empty()) Theme::drawText(message.c_str(), cx - 280,
                                              compact ? top + 486 : cy + 299,
                                              14, Theme::active);
        EndDrawing();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, back)) return std::nullopt;
            if (CheckCollisionPointRec(mouse, prev) && page > 0) --page;
            if (CheckCollisionPointRec(mouse, next) &&
                (page + 1) * rowsPerPage < static_cast<int>(files.size())) ++page;
            for (int ix = 0; ix < static_cast<int>(presets.size()); ++ix) {
                Rectangle row = {static_cast<float>(cx - 280),
                                 static_cast<float>(presetTop + ix * rowStep), 560,
                                 static_cast<float>(rowHeight)};
                if (CheckCollisionPointRec(mouse, row)) return presets[ix];
            }
            for (int ix = 0; ix < rowsPerPage &&
                             page * rowsPerPage + ix < static_cast<int>(files.size()); ++ix) {
                Rectangle row = {static_cast<float>(cx - 280),
                                 static_cast<float>(savedTop + ix * rowStep), 560,
                                 static_cast<float>(rowHeight)};
                if (CheckCollisionPointRec(mouse, row)) {
                    try { return SceneLibrary::load(files[page * rowsPerPage + ix]); }
                    catch (const std::exception&) { message = "Не удалось открыть этот проект"; }
                }
            }
        }
        if (IsKeyPressed(KEY_ESCAPE)) return std::nullopt;
    }
    return std::nullopt;
}

void showSettings() {
    while (!WindowShouldClose()) {
        int centerX = GetScreenWidth() / 2;
        int centerY = GetScreenHeight() / 2;
        Rectangle ms = {static_cast<float>(centerX - 215),
                        static_cast<float>(centerY - 192), 208, 46};
        Rectangle kh = {static_cast<float>(centerX + 7),
                        static_cast<float>(centerY - 192), 208, 46};
        Rectangle gd = {static_cast<float>(centerX - 215),
                        static_cast<float>(centerY - 104), 430, 44};
        Rectangle tr = {static_cast<float>(centerX - 215),
                        static_cast<float>(centerY - 54), 430, 44};
        Rectangle lb = {static_cast<float>(centerX - 215),
                        static_cast<float>(centerY - 4), 430, 44};
        Rectangle fx = {static_cast<float>(centerX - 215),
                        static_cast<float>(centerY + 46), 430, 44};
        Rectangle rs = {static_cast<float>(centerX - 215),
                        static_cast<float>(centerY + 114), 430, 44};
        Rectangle back = {static_cast<float>(centerX - 215),
                          static_cast<float>(centerY + 166), 430, 44};
        BeginDrawing();
        ClearBackground(Theme::background);
        Theme::gothicBackdrop();
        DrawRectangleRounded({static_cast<float>(centerX - 240),
                              static_cast<float>(centerY - 285), 480, 570},
                             0.025f, 6, Fade(Theme::panel, 0.97f));
        DrawRectangleRoundedLinesEx({static_cast<float>(centerX - 240),
                                     static_cast<float>(centerY - 285), 480, 570},
                                    0.025f, 6, 1, Theme::border);
        Theme::drawText("НАСТРОЙКИ", centerX - 215, centerY - 257, 29, Theme::text);
        Theme::drawText("ЕДИНИЦЫ СКОРОСТИ", centerX - 215, centerY - 220, 14, Theme::muted);
        Theme::drawText("ОТОБРАЖЕНИЕ СЦЕНЫ", centerX - 215, centerY - 132, 14, Theme::muted);
        Theme::button(ms, !ViewSettings::kilometersPerHour(), true);
        Theme::button(kh, ViewSettings::kilometersPerHour(), true);
        Theme::button(gd, ViewSettings::grid2D(), true);
        Theme::button(tr, ViewSettings::trails(), true);
        Theme::button(lb, ViewSettings::labels(), true);
        Theme::button(fx, ViewSettings::effects(), true);
        Theme::button(rs, false, true);
        Theme::button(back, false, true);
        Theme::centeredText("МЕТРЫ В СЕКУНДУ", ms, 15, Theme::text);
        Theme::centeredText("КИЛОМЕТРЫ В ЧАС", kh, 15, Theme::text);
        Theme::centeredText(ViewSettings::grid2D() ? "СЕТКА: ВКЛ" : "СЕТКА: ВЫКЛ", gd, 17, Theme::text);
        Theme::centeredText(ViewSettings::trails() ? "ТРАЕКТОРИИ: ВКЛ" : "ТРАЕКТОРИИ: ВЫКЛ", tr, 17, Theme::text);
        Theme::centeredText(ViewSettings::labels() ? "ПОДПИСИ ТЕЛ: ВКЛ" : "ПОДПИСИ ТЕЛ: ВЫКЛ", lb, 17, Theme::text);
        Theme::centeredText(ViewSettings::effects() ? "СВЕЧЕНИЕ: ВКЛ" : "СВЕЧЕНИЕ: ВЫКЛ", fx, 17, Theme::text);
        Theme::centeredText("СБРОСИТЬ НАСТРОЙКИ", rs, 17, Theme::muted);
        Theme::centeredText("НАЗАД", back, 17, Theme::text);
        Theme::drawText("ESC — вернуться в меню", centerX - 215,
                        centerY + 243, 14, Theme::muted);
        EndDrawing();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, ms)) ViewSettings::kilometersPerHour() = false;
            if (CheckCollisionPointRec(mouse, kh)) ViewSettings::kilometersPerHour() = true;
            if (CheckCollisionPointRec(mouse, gd)) ViewSettings::grid2D() = !ViewSettings::grid2D();
            if (CheckCollisionPointRec(mouse, tr)) ViewSettings::trails() = !ViewSettings::trails();
            if (CheckCollisionPointRec(mouse, lb)) ViewSettings::labels() = !ViewSettings::labels();
            if (CheckCollisionPointRec(mouse, fx)) ViewSettings::effects() = !ViewSettings::effects();
            if (CheckCollisionPointRec(mouse, rs)) ViewSettings::reset();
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
