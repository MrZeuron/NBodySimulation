#pragma once

#include <raylib.h>
#include <cmath>
#include <string>

// Общие цвета и элементы оформления меню и экрана симуляции.
namespace Theme {
    const Color background = {3, 3, 4, 255};
    const Color panel = {12, 11, 12, 255};
    const Color panelAlt = {22, 18, 19, 255};
    const Color border = {52, 34, 37, 255};
    const Color muted = {145, 135, 137, 255};
    const Color text = {232, 226, 226, 255};
    const Color secondary = {73, 13, 23, 255};
    const Color accent = {157, 31, 45, 255};
    const Color active = {208, 54, 64, 255};
    const Color grid = {34, 29, 30, 255};
    const Color trail = {103, 50, 56, 155};

    inline Font& uiFont() {
        static Font font = {};
        return font;
    }

    inline void loadFont() {
        if (uiFont().texture.id != 0) return;
        int codepoints[351];
        int count = 0;
        for (int c = 32; c <= 126; ++c) codepoints[count++] = c;
        for (int c = 0x400; c <= 0x4FF; ++c) codepoints[count++] = c;
        std::string path = std::string(GetApplicationDirectory()) + "assets/fonts/DejaVuSans.ttf";
        if (!FileExists(path.c_str())) path = "assets/fonts/DejaVuSans.ttf";
        if (FileExists(path.c_str())) {
            uiFont() = LoadFontEx(path.c_str(), 36, codepoints, count);
            if (uiFont().texture.id != 0) SetTextureFilter(uiFont().texture, TEXTURE_FILTER_BILINEAR);
        }
    }

    inline void unloadFont() {
        if (uiFont().texture.id != 0 && uiFont().texture.id != GetFontDefault().texture.id) {
            UnloadFont(uiFont());
        }
        uiFont() = {};
    }

    inline Font font() {
        if (uiFont().texture.id == 0) return GetFontDefault();
        return uiFont();
    }

    inline int textWidth(const char* label, int size) {
        return static_cast<int>(MeasureTextEx(font(), label, static_cast<float>(size), 1.0f).x);
    }

    inline void drawText(const char* label, int x, int y, int size, Color color) {
        DrawTextEx(font(), label, {static_cast<float>(x), static_cast<float>(y)},
                   static_cast<float>(size), 1.0f, color);
    }

    inline void surface(int x, int y, int width, int height) {
        DrawRectangleGradientV(x, y, width, height,
                               {21, 17, 18, 255}, panel);
        DrawLine(x + 1, y + 1, x + width - 2, y + 1, Fade(accent, 0.09f));
    }

    inline void button(Rectangle bounds, bool selected, bool enabled) {
        bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
        bool pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        Color fill = panelAlt;
        Color line = border;
        if (selected) { fill = {36, 16, 20, 255}; line = accent; }
        if (hovered) { fill = {39, 20, 23, 255}; line = accent; }
        if (pressed) { fill = {49, 19, 24, 255}; line = active; }
        if (!enabled) { fill = panel; line = grid; }
        if (selected || hovered) {
            float pulse = 0.035f + 0.018f * (0.5f + 0.5f * sinf(static_cast<float>(GetTime()) * 2.0f));
            DrawRectangleRounded({bounds.x - 3, bounds.y - 3, bounds.width + 6, bounds.height + 6}, 0.18f, 8, Fade(accent, pulse));
        }
        DrawRectangleRounded(bounds, 0.18f, 8, fill);
        DrawRectangleRoundedLinesEx(bounds, 0.18f, 8, 1.0f, line);
        DrawLineEx({bounds.x + 12, bounds.y + 2},
                   {bounds.x + bounds.width - 12, bounds.y + 2}, 1.0f,
                   Fade(active, enabled ? 0.11f : 0.05f));
        if (selected) DrawRectangleRounded({bounds.x + 4, bounds.y + 7, 3, bounds.height - 14}, 0.5f, 4, active);
    }

    inline void centeredText(const char* label, Rectangle bounds, int size, Color color) {
        int width = textWidth(label, size);
        drawText(label, static_cast<int>(bounds.x + (bounds.width - width) / 2),
                 static_cast<int>(bounds.y + (bounds.height - size) / 2), size, color);
    }

    inline void eyeMark(int x, int y, float size, Color color) {
        float pulse = 0.88f + 0.12f * sinf(static_cast<float>(GetTime()) * 1.3f);
        DrawEllipseLines(x, y, size * pulse, size * 0.48f * pulse, Fade(color, 0.78f));
        DrawCircle(x, y, size * 0.20f, Fade(color, 0.88f));
        DrawCircle(x, y, size * 0.09f, background);
        DrawLine(x, y - static_cast<int>(size * 0.74f), x, y - static_cast<int>(size * 0.54f), Fade(color, 0.5f));
        DrawLine(x, y + static_cast<int>(size * 0.54f), x, y + static_cast<int>(size * 0.74f), Fade(color, 0.5f));
    }

    inline void gothicBackdrop() {
        int width = GetScreenWidth();
        int height = GetScreenHeight();
        DrawRectangleGradientV(0, 0, width, height,
                               {14, 12, 13, 255}, background);
        Color stone = {139, 119, 122, 255};
        for (int side = 0; side < 2; ++side) {
            float center = side == 0 ? width * 0.12f : width * 0.88f;
            for (int layer = 0; layer < 3; ++layer) {
                float half = width * (0.07f + layer * 0.025f);
                float top = height * (0.19f + layer * 0.045f);
                float bottom = height * 0.92f;
                Vector2 previous = {center - half, bottom};
                for (int i = 1; i <= 28; ++i) {
                    float t = static_cast<float>(i) / 28.0f;
                    float x = center - half + 2.0f * half * t;
                    float arch = sinf(PI * t);
                    float y = bottom - (bottom - top) * arch;
                    Vector2 next = {x, y};
                    DrawLineEx(previous, next, 1.0f,
                               Fade(stone, 0.055f - layer * 0.009f));
                    previous = next;
                }
                DrawLineEx({center - half, bottom}, {center - half, bottom - height * 0.12f},
                           1.0f, Fade(stone, 0.04f));
                DrawLineEx({center + half, bottom}, {center + half, bottom - height * 0.12f},
                           1.0f, Fade(stone, 0.04f));
            }
            float x = side == 0 ? width * 0.035f : width * 0.965f;
            DrawLineEx({x, height * 0.30f}, {x, height * 0.40f}, 1.0f, Fade(accent, 0.25f));
            DrawLineEx({x - 5, height * 0.33f}, {x + 5, height * 0.33f}, 1.0f, Fade(accent, 0.25f));
        }
        DrawRectangleGradientH(0, 0, width, height,
                               Fade(background, 0.55f), Fade(background, 0.0f));
        DrawRectangleGradientH(0, 0, width, height,
                               Fade(background, 0.0f), Fade(background, 0.55f));
    }
}
