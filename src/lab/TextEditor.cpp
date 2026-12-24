#include "TextEditor.h"
#include "../visualization/Theme.h"
#include <algorithm>

namespace {
bool pressed(int key) { return IsKeyPressed(key) || IsKeyPressedRepeat(key); }
float widthOf(const std::string& s) { return MeasureTextEx(Theme::font(), s.c_str(), 16, 1).x; }
std::string cleanText(const std::string& s, bool multiline) {
    std::string res;
    for (unsigned char ch : s) {
        if (ch >= 32 && ch != 127) res += static_cast<char>(ch);
        else if (ch == '\n' && multiline) res += '\n';
        else if (ch == '\t') res += "  ";
    }
    return res;
}
}

std::size_t TextEditor::previous(const std::string& s, std::size_t ix) {
    if (ix == 0) return 0;
    --ix;
    while (ix > 0 && (static_cast<unsigned char>(s[ix]) & 0xC0) == 0x80) --ix;
    return ix;
}
std::size_t TextEditor::next(const std::string& s, std::size_t ix) {
    if (ix >= s.size()) return s.size();
    ++ix;
    while (ix < s.size() && (static_cast<unsigned char>(s[ix]) & 0xC0) == 0x80) ++ix;
    return ix;
}
void TextEditor::set(const std::string& value) {
    text = value;
    caret = anchor = text.size();
    scroll = 0;
    horizontal = 0;
}
void TextEditor::eraseSelection() {
    std::size_t start = std::min(caret, anchor);
    text.erase(start, std::max(caret, anchor) - start);
    caret = anchor = start;
}
void TextEditor::insert(const std::string& value, std::size_t limit) {
    if (text.size() - selected().size() + value.size() > limit) return;
    eraseSelection();
    text.insert(caret, value);
    caret += value.size();
    anchor = caret;
}
void TextEditor::backspace() {
    if (caret != anchor) { eraseSelection(); return; }
    anchor = previous(text, caret);
    eraseSelection();
}
void TextEditor::remove() {
    if (caret == anchor) anchor = next(text, caret);
    eraseSelection();
}
void TextEditor::move(int direction, bool select) {
    if (!select && caret != anchor) caret = direction < 0 ? std::min(caret, anchor) : std::max(caret, anchor);
    else caret = direction < 0 ? previous(text, caret) : next(text, caret);
    if (!select) anchor = caret;
}
void TextEditor::selectAll() { anchor = 0; caret = text.size(); }
std::string TextEditor::selected() const {
    return text.substr(std::min(caret, anchor), std::max(caret, anchor) - std::min(caret, anchor));
}

std::vector<TextEditor::Row> TextEditor::rows(float width, bool multiline) const {
    std::vector<Row> res;
    std::size_t start = 0, ix = 0;
    float lineWidth = 0;
    while (ix < text.size()) {
        std::size_t end = next(text, ix);
        float advance = widthOf(text.substr(ix, end - ix));
        if (text[ix] == '\n') { res.push_back({start, ix}); start = end; lineWidth = 0; }
        else if (multiline && ix > start && lineWidth + 1 + advance > width) {
            res.push_back({start, ix}); start = ix; lineWidth = advance;
        } else {
            lineWidth += (ix > start ? 1 : 0) + advance;
        }
        ix = end;
    }
    res.push_back({start, text.size()});
    return res;
}

void TextEditor::handle(Rectangle bounds, bool multiline, std::size_t limit) {
    std::size_t oldCaret = caret;
    std::size_t oldSize = text.size();
    bool inside = CheckCollisionPointRec(GetMousePosition(), bounds);
    auto layout = rows(bounds.width - 20, multiline);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        focused = inside;
        if (inside) {
            int row = std::clamp(static_cast<int>((GetMouseY() - bounds.y - 8) / 22) + scroll,
                                 0, static_cast<int>(layout.size()) - 1);
            caret = layout[row].start;
            while (caret < layout[row].end) {
                std::size_t end = next(text, caret);
                if (widthOf(text.substr(layout[row].start, end - layout[row].start)) > GetMouseX() - bounds.x - 8 + horizontal) break;
                caret = end;
            }
            if (!IsKeyDown(KEY_LEFT_SHIFT) && !IsKeyDown(KEY_RIGHT_SHIFT)) anchor = caret;
        }
    }
    if (inside && multiline) scroll = std::max(0, scroll - static_cast<int>(GetMouseWheelMove() * 3));
    if (!focused) return;
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (ctrl) {
        if (IsKeyPressed(KEY_A)) selectAll();
        if (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X)) SetClipboardText(selected().c_str());
        if (IsKeyPressed(KEY_X)) eraseSelection();
        if (IsKeyPressed(KEY_V)) {
            const char* clipboard = GetClipboardText();
            if (clipboard) insert(cleanText(clipboard, multiline), limit);
        }
    }
    if (pressed(KEY_LEFT)) move(-1, shift);
    if (pressed(KEY_RIGHT)) move(1, shift);
    if (pressed(KEY_BACKSPACE)) backspace();
    if (pressed(KEY_DELETE)) remove();
    int row = 0;
    for (std::size_t ix = 0; ix < layout.size(); ++ix) {
        if (caret >= layout[ix].start && caret <= layout[ix].end) { row = static_cast<int>(ix); break; }
    }
    if (pressed(KEY_HOME)) caret = ctrl ? 0 : layout[row].start;
    if (pressed(KEY_END)) caret = ctrl ? text.size() : layout[row].end;
    if (pressed(KEY_UP) || pressed(KEY_DOWN)) {
        std::size_t column = caret - layout[row].start;
        row = std::clamp(row + (pressed(KEY_UP) ? -1 : 1), 0, static_cast<int>(layout.size()) - 1);
        caret = std::min(layout[row].end, layout[row].start + column);
        while (caret > layout[row].start && caret < text.size() &&
               (static_cast<unsigned char>(text[caret]) & 0xC0) == 0x80) --caret;
    }
    if (!shift && (pressed(KEY_HOME) || pressed(KEY_END) || pressed(KEY_UP) || pressed(KEY_DOWN))) anchor = caret;
    if (multiline && (pressed(KEY_ENTER) || pressed(KEY_KP_ENTER))) insert("\n", limit);
    for (int ch = GetCharPressed(); ch != 0; ch = GetCharPressed()) {
        if (ctrl || ch < 32 || ch == 127) continue;
        int bytes = 0;
        const char* cp = CodepointToUTF8(ch, &bytes);
        insert(std::string(cp, bytes), limit);
    }
    if (IsKeyPressed(KEY_ESCAPE)) focused = false;
    layout = rows(bounds.width - 20, multiline);
    int visible = std::max(1, static_cast<int>((bounds.height - 16) / 22));
    if (caret != oldCaret || text.size() != oldSize) {
        for (std::size_t ix = 0; ix < layout.size(); ++ix) {
            if (caret >= layout[ix].start && caret <= layout[ix].end) {
                scroll = std::clamp(scroll, std::max(0, static_cast<int>(ix) - visible + 1), static_cast<int>(ix));
                break;
            }
        }
    }
    scroll = std::clamp(scroll, 0, std::max(0, static_cast<int>(layout.size()) - visible));
    if (!multiline) horizontal = std::max(0.0f, widthOf(text.substr(0, caret)) - bounds.width + 24);
}

void TextEditor::draw(Rectangle bounds, bool multiline, int clipTop) const {
    int top = std::max(clipTop, static_cast<int>(bounds.y));
    int bottom = std::min(GetScreenHeight(), static_cast<int>(bounds.y + bounds.height));
    if (bottom <= top) return;
    BeginScissorMode(static_cast<int>(bounds.x), top, static_cast<int>(bounds.width), bottom - top);
    DrawRectangleRec(bounds, Theme::panelAlt);
    DrawRectangleLinesEx(bounds, 1, focused ? Theme::active : Theme::border);
    auto layout = rows(bounds.width - 20, multiline);
    for (int ix = scroll; ix < static_cast<int>(layout.size()); ++ix) {
        float y = bounds.y + 8 + (ix - scroll) * 22;
        if (y >= bounds.y + bounds.height) break;
        const Row& row = layout[ix];
        std::size_t start = std::max(row.start, std::min(caret, anchor));
        std::size_t end = std::min(row.end, std::max(caret, anchor));
        if (start < end) {
            float left = widthOf(text.substr(row.start, start - row.start));
            float width = widthOf(text.substr(start, end - start));
            DrawRectangleRec({bounds.x + 8 + left - horizontal, y, width, 22}, Fade(Theme::active, 0.3f));
        }
        Theme::drawText(text.substr(row.start, row.end - row.start).c_str(),
                        static_cast<int>(bounds.x + 8 - horizontal), static_cast<int>(y), 16, Theme::text);
        if (focused && caret >= row.start && caret <= row.end &&
            static_cast<int>(GetTime() * 2) % 2 == 0) {
            float left = widthOf(text.substr(row.start, caret - row.start));
            DrawRectangleRec({bounds.x + 8 + left - horizontal, y, 1, 19}, Theme::text);
        }
    }
    EndScissorMode();
}
