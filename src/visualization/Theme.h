#pragma once

#include <raylib.h>
#include <cmath>
#include <cstdlib>
#include <string>

// Общие цвета и элементы оформления меню и экрана симуляции.
namespace Theme {
    const Color background = {5, 5, 7, 255};
    const Color panel = {14, 14, 17, 255};
    const Color panelAlt = {24, 23, 27, 255};
    const Color border = {61, 52, 56, 255};
    const Color muted = {165, 157, 161, 255};
    const Color text = {239, 236, 237, 255};
    const Color secondary = {66, 27, 36, 255};
    const Color accent = {151, 54, 66, 255};
    const Color active = {220, 87, 97, 255};
    const Color grid = {39, 38, 42, 255};
    const Color trail = {130, 77, 87, 150};

    inline Font& uiFont() {
        static Font font = {};
        return font;
    }

    inline void loadFont() {
        if (uiFont().texture.id != 0) return;
        int codepoints[357];
        int count = 0;
        for (int c = 32; c <= 126; ++c) codepoints[count++] = c;
        for (int c = 0x400; c <= 0x4FF; ++c) codepoints[count++] = c;
        codepoints[count++] = 0x00B7; // ·
        codepoints[count++] = 0x00D7; // ×
        codepoints[count++] = 0x2013; // –
        codepoints[count++] = 0x2014; // —
        codepoints[count++] = 0x2026; // …
        codepoints[count++] = 0x2212; // −
        const char* windowsDirectory = std::getenv("WINDIR");
        const std::string fontDirectory = windowsDirectory
            ? std::string(windowsDirectory) + "/Fonts/" : "C:/Windows/Fonts/";
        std::string path = fontDirectory + "arial.ttf";
        if (!FileExists(path.c_str())) path = fontDirectory + "segoeui.ttf";
        if (!FileExists(path.c_str())) path = "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf";
        if (!FileExists(path.c_str())) path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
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

    inline void drawText(const char* label, int x, int y, int size, Color col) {
        DrawTextEx(font(), label, {static_cast<float>(x), static_cast<float>(y)},
                   static_cast<float>(size), 1.0f, col);
    }

    inline void surface(int x, int y, int width, int height) {
        DrawRectangle(x, y, width, height, panel);
        DrawLine(x + 1, y + 1, x + width - 2, y + 1, Fade(text, 0.055f));
    }

    inline void button(Rectangle bounds, bool selected, bool enabled) {
        bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
        bool pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        Color fill = panelAlt;
        Color line = border;
        if (selected) { fill = {43, 26, 33, 255}; line = accent; }
        if (hovered) { fill = {36, 31, 36, 255}; line = active; }
        if (pressed) { fill = {56, 33, 39, 255}; line = active; }
        if (!enabled) { fill = panel; line = grid; }
        if (selected || hovered) {
            float pulse = 0.05f + 0.015f * (0.5f + 0.5f * sinf(static_cast<float>(GetTime()) * 2.0f));
            DrawRectangleRounded({bounds.x - 2, bounds.y - 2, bounds.width + 4, bounds.height + 4}, 0.12f, 6, Fade(accent, pulse));
        }
        DrawRectangleRounded(bounds, 0.12f, 6, fill);
        DrawRectangleRoundedLinesEx(bounds, 0.12f, 6, 1.0f, line);
        DrawLineEx({bounds.x + 12, bounds.y + 2},
                   {bounds.x + bounds.width - 12, bounds.y + 2}, 1.0f,
                   Fade(active, enabled ? 0.11f : 0.05f));
        if (selected) DrawRectangleRounded({bounds.x + 4, bounds.y + 7, 3, bounds.height - 14}, 0.5f, 4, active);
    }

    inline void centeredText(const char* label, Rectangle bounds, int size, Color col) {
        while (size > 11 && textWidth(label, size) > bounds.width - 20) --size;
        int width = textWidth(label, size);
        drawText(label, static_cast<int>(bounds.x + (bounds.width - width) / 2),
                 static_cast<int>(bounds.y + (bounds.height - size) / 2), size, col);
    }

    inline void fitText(const char* label, Rectangle bounds, int size, Color col) {
        while (size > 11 && textWidth(label, size) > bounds.width) --size;
        drawText(label, static_cast<int>(bounds.x), static_cast<int>(bounds.y), size, col);
    }

    inline void eyeMark(int x, int y, float size, Color col) {
        float pulse = 0.88f + 0.12f * sinf(static_cast<float>(GetTime()) * 1.3f);
        DrawEllipseLines(x, y, size * pulse, size * 0.48f * pulse, Fade(col, 0.78f));
        DrawCircle(x, y, size * 0.20f, Fade(col, 0.88f));
        DrawCircle(x, y, size * 0.09f, background);
        DrawLine(x, y - static_cast<int>(size * 0.74f), x, y - static_cast<int>(size * 0.54f), Fade(col, 0.5f));
        DrawLine(x, y + static_cast<int>(size * 0.54f), x, y + static_cast<int>(size * 0.74f), Fade(col, 0.5f));
    }

    inline void gothicBackdrop() {
        int width = GetScreenWidth();
        int height = GetScreenHeight();
        DrawRectangleGradientV(0, 0, width, height,
                               {13, 13, 16, 255}, background);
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
