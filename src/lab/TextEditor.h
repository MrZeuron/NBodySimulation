#pragma once
#include <raylib.h>
#include <string>
#include <vector>

// UTF-8 редактируется по границам символов; индексы строки всегда в байтах.
class TextEditor {
public:
    std::string text;
    std::size_t caret = 0, anchor = 0;
    bool focused = false;
    void set(const std::string& value);
    void insert(const std::string& value, std::size_t limit = 32000);
    void backspace();
    void remove();
    void move(int direction, bool select);
    void selectAll();
    std::string selected() const;
    void handle(Rectangle bounds, bool multiline, std::size_t limit = 32000);
    void draw(Rectangle bounds, bool multiline, int clipTop = 0) const;

private:
    int scroll = 0;
    float horizontal = 0;
    struct Row { std::size_t start, end; };
    std::vector<Row> rows(float width, bool multiline) const;
    void eraseSelection();
    static std::size_t previous(const std::string& s, std::size_t ix);
    static std::size_t next(const std::string& s, std::size_t ix);
};
