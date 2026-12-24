#include "Laboratory.h"
#include "Calculator.h"
#include "../visualization/Renderer.h"
#include "../visualization/Theme.h"
#include "../visualization/NumberFormat.h"
#include "../visualization/ViewSettings.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
constexpr Color PREDICTED{203, 184, 143, 220};
constexpr double PI_VALUE = 3.14159265358979323846;
const char* tools[] = {"Выбор / тела", "Карандаш", "Линейка", "Циркуль",
                       "Эллипс", "Транспортир", "Ластик"};
bool clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), r);
}
void button(Rectangle r, const char* text, bool selected = false, bool enabled = true) {
    Theme::button(r, selected, enabled);
    Theme::centeredText(text, r, 14, enabled ? Theme::text : Theme::muted);
}
std::string precise(double val) {
    std::ostringstream s;
    s << std::setprecision(9) << std::fixed << val;
    std::string res = s.str();
    while (res.back() == '0') res.pop_back();
    if (res.back() == '.') res.pop_back();
    return res;
}
std::vector<std::string> helpLines() {
    return {
        "КАК ПРОВЕСТИ ЭКСПЕРИМЕНТ",
        "1. Поставьте тела на паузе. Измерьте расстояние линейкой: щелчок по телу привязывает точку к его центру.",
        "2. Запишите расчёт в блокнот. Постройте свою окружность, эллипс или свободную линию. Автоматического подбора орбиты здесь нет.",
        "3. Выберите тело и откройте «Параметры». Введите массу, положение и скорость. Угол задаётся от +X к +Y, по часовой стрелке экрана.",
        "4. Запустите время. Сравните светлый пунктир прогноза с красным следом. «Сброс» вернёт тела к началу, сохранив построения.",
        "ЕДИНИЦЫ И ОГРАНИЧЕНИЯ",
        "Формулы используют нормированные единицы: L = миллион км, M = масса Солнца, T = 1227,5879434 с. G = 0,2. Переводы согласованы с гравитационной постоянной СИ.",
        "Свойства скорости можно вводить в м/с или км/ч; пересчёт в L/T выполняется явно. В блокноте допустимы только введённые вами числа.",
        "Это ньютоновская N-body модель в плоскости. Чёрная дыра здесь — массивное тело, без релятивистских эффектов. Размеры тел условные.",
        "ТЯГОТЕНИЕ НЬЮТОНА",
        "F = G*M*m/r^2; a = F/m. Сила направлена к другому телу. Векторно: a_j = G*M_j*dr/r^3. Вклады всех тел складываются.",
        "Для защиты от сингулярности r в знаменателе ограничен снизу одной L. При r < 1 сила сглажена, поэтому формулы идеальных орбит там неприменимы.",
        "При контакте тела сливаются: масса складывается, скорость равна суммарному импульсу, делённому на общую массу. Это неупругий удар.",
        "ПЕРВАЯ КОСМИЧЕСКАЯ СКОРОСТЬ",
        "Для круговой орбиты малого спутника: v = sqrt(G*M/r). Это тангенциальная скорость относительно центра, перпендикулярная радиусу.",
        "Если массы сравнимы, относительная круговая скорость: v_rel = sqrt(G*(M+m)/r). Оба тела обращаются вокруг общего центра масс.",
        "КРУГ И ЭЛЛИПС",
        "Круг — частный случай эллипса с e = 0. Центральное тело находится в фокусе эллипса, а не в его геометрическом центре.",
        "x^2/a^2 + y^2/b^2 = 1; c = sqrt(a^2-b^2); e = c/a. Здесь a — большая полуось, b — малая; перед формулой поверните оси эллипса.",
        "Для двух тел вне сглаженной области: v^2 = G*(M+m)*(2/r - 1/a). Это формула живых сил; r — текущее расстояние, a — большая полуось относительной орбиты.",
        "ЗАКОНЫ КЕПЛЕРА",
        "Первый: связанная орбита двух тел — эллипс с фокусом в центре притяжения. Второй: радиус-вектор за равные интервалы заметает равные площади.",
        "Третий: P^2 = 4*pi^2*a^3 / (G*(M+m)). P — период. Законы точны для двух точечных тел с силой 1/r^2; другие тела возмущают орбиту.",
        "ЧТО МЕНЯЕТ ОРБИТУ",
        "При фиксированном r увеличение массы центра повышает нужную круговую скорость. Увеличение расстояния понижает её как 1/sqrt(r).",
        "Модуль и направление относительной скорости определяют форму орбиты. Радиальная составляющая меняет расстояние; слишком большая скорость может дать уход из системы.",
        "КАК ЧИТАТЬ ГРАФИК",
        "Светлый пунктир — ваш прогноз, красная линия — фактический след в неподвижных координатах карты. При движении центра прогноз тоже должен учитывать это движение.",
        "Сброс очищает фактический след. «Начало здесь» назначает текущее состояние новым началом. Построения при обоих действиях сохраняются.",
        "МЕТОДЫ РАСЧЁТА",
        "Эйлер прост, но заметно накапливает ошибку энергии. Верле подходит для длительных орбит. Рунге–Кутта использует четыре стадии; формулы видны в свойствах тела.",
        "Постоянный шаг h = 0,02 T. Ползунок меняет темп прохождения модельного времени. Траектории хранятся с ограниченной детализацией.",
        "КАЛЬКУЛЯТОР",
        "+ - * / ^, скобки, pi, sqrt, abs, sin, cos. Углы sin/cos вводятся в радианах: градусы*pi/180. Enter вычисляет; «В заметки» добавляет результат.",
        "Источники: NASA Science, Orbits and Kepler's Laws; Basics of Space Flight, Chapter 3. Адреса приведены в README."
    };
}
std::vector<std::string> wrap(const std::vector<std::string>& paragraphs, int width) {
    std::vector<std::string> lines;
    for (const auto& text : paragraphs) {
        std::istringstream words(text);
        std::string word, line;
        while (words >> word) {
            std::string next = line.empty() ? word : line + " " + word;
            if (!line.empty() && Theme::textWidth(next.c_str(), 15) > width) {
                lines.push_back(line); line = word;
            } else line = next;
        }
        lines.push_back(line);
        lines.push_back("");
    }
    return lines;
}
}

void Laboratory::restore(const std::vector<Construction>& ds, const std::string& text) {
    board.restore(ds);
    notes.set(text);
}
bool Laboratory::textFocused() const {
    if (notes.focused || expression.focused) return true;
    for (const auto& f : fields) if (f.focused) return true;
    return false;
}
void Laboratory::cancelDrawing() {
    dragging = secondStage = false;
    angleToBody = false;
    draft.ps.clear();
}
void Laboratory::openPanel(LabPanel next, const Simulation& sim, int bi) {
    panel = panel == next ? LabPanel::None : next;
    notes.focused = expression.focused = false;
    for (auto& f : fields) f.focused = false;
    cancelDrawing();
    if (panel == LabPanel::Parameters) fillParameters(sim, bi);
}
void Laboratory::fillParameters(const Simulation& sim, int bi) {
    editedBody = bi;
    if (bi < 0 || static_cast<std::size_t>(bi) >= sim.bodyCount()) return;
    const auto& b = sim.body(bi);
    speedKmh = ViewSettings::kilometersPerHour();
    fields[0].set(editableNumber(b.mass() * DisplayUnits::tonnesPerMassUnit));
    fields[1].set(precise(b.position()[0]));
    fields[2].set(precise(b.position()[1]));
    fields[3].set(precise(DisplayUnits::speedValue(polar ? b.velocity().norm() : b.velocity()[0], speedKmh)));
    fields[4].set(precise(polar ? std::atan2(b.velocity()[1], b.velocity()[0]) * 180 / PI_VALUE :
                                           DisplayUnits::speedValue(b.velocity()[1], speedKmh)));
}
void Laboratory::parameters(double& m, VectorND& p, VectorND& v) const {
    m = parseReadableNumber(fields[0].text) / DisplayUnits::tonnesPerMassUnit;
    p[0] = parseReadableNumber(fields[1].text);
    p[1] = parseReadableNumber(fields[2].text);
    double a = parseReadableNumber(fields[3].text) / DisplayUnits::speedUnit(speedKmh);
    double b = parseReadableNumber(fields[4].text);
    if (polar) {
        if (a < 0) throw std::invalid_argument("Модуль скорости не может быть отрицательным");
        v[0] = a * std::cos(b * PI_VALUE / 180);
        v[1] = a * std::sin(b * PI_VALUE / 180);
    } else { v[0] = a; v[1] = b / DisplayUnits::speedUnit(speedKmh); }
    if (!std::isfinite(m) || m <= 0 || !std::isfinite(p.norm()) || !std::isfinite(v.norm()) ||
        p.norm() > 1e9 || v.norm() > 1e6) throw std::invalid_argument("Проверьте диапазон параметров");
}
Rectangle Laboratory::noteBounds() const {
    return {static_cast<float>(GetScreenWidth() - 354), 156, 338,
            static_cast<float>(std::max(100, GetScreenHeight() - 376))};
}
Rectangle Laboratory::expressionBounds() const {
    Rectangle notes = noteBounds();
    return {notes.x, notes.y + notes.height + 35, notes.width, 40};
}
Rectangle Laboratory::fieldBounds(int ix) const {
    return {static_cast<float>(GetScreenWidth() - 354), 206.0f + ix * 62 - parameterScroll, 338, 34};
}

void Laboratory::finishDrawing() {
    dragging = secondStage = false;
    try { board.add(draft); message.clear(); }
    catch (const std::exception& e) { message = e.what(); }
    draft.ps.clear();
}

bool Laboratory::handle(Renderer& ren, const Simulation& sim, int bi, bool observer) {
    command = LabCommand::None;
    message.clear();
    bool typing = textFocused();
    if (!typing && IsKeyPressed(KEY_B)) { openPanel(LabPanel::Notebook, sim, bi); return true; }
    if (IsKeyPressed(KEY_F1)) { openPanel(LabPanel::Reference, sim, bi); return true; }
    if (IsKeyPressed(KEY_ESCAPE) && (dragging || secondStage || angleToBody)) { cancelDrawing(); return true; }
    if (IsKeyPressed(KEY_ESCAPE) && panel != LabPanel::None && !typing) {
        openPanel(panel, sim, bi); return true;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        cancelDrawing();
        notes.focused = expression.focused = false;
        for (auto& f : fields) f.focused = false;
        return false;
    }
    if (clicked({0, 64, 190, 42})) {
        toolsTab = GetMouseX() >= 83;
        cancelDrawing();
        if (!toolsTab) tool = DrawingTool::Select;
        return true;
    }
    if (!observer && panel == LabPanel::None && bi >= 0 &&
        clicked({static_cast<float>(GetScreenWidth() - 160), 78, 144, 28})) {
        openPanel(LabPanel::Parameters, sim, bi); return true;
    }
    if (toolsTab && GetMouseX() < 190 && GetMouseY() >= 106 && GetMouseY() < GetScreenHeight() - 150) {
        toolScroll = std::clamp(toolScroll - static_cast<int>(GetMouseWheelMove() * 36), 0,
                                std::max(0, 457 - (GetScreenHeight() - 256)));
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            notes.focused = expression.focused = false;
            for (auto& f : fields) f.focused = false;
            for (int ix = 0; ix < 7; ++ix) {
                if (!observer && clicked({10, 112.0f + ix * 29 - toolScroll, 170, 25})) {
                    tool = static_cast<DrawingTool>(ix); cancelDrawing();
                }
            }
            float y = 321.0f - toolScroll;
            if (!observer && clicked({10, y, 81, 26})) { cancelDrawing(); board.undo(); }
            if (!observer && clicked({99, y, 81, 26})) { cancelDrawing(); board.clear(); }
            if (clicked({10, y + 34, 170, 26})) openPanel(LabPanel::Notebook, sim, bi);
            if (clicked({10, y + 68, 170, 26})) openPanel(LabPanel::Reference, sim, bi);
            if (clicked({10, y + 102, 170, 26})) openPanel(LabPanel::Parameters, sim, bi);
            if (!observer && clicked({10, y + 136, 170, 26})) {
                cancelDrawing();
                if (bi < 0 || static_cast<std::size_t>(bi) >= sim.bodyCount()) message = "Выберите измеряемое тело инструментом «Выбор»";
                else { tool = DrawingTool::Protractor; angleToBody = true; }
            }
        }
        return true;
    }
    if (panel != LabPanel::None) {
        bool consumed = handlePanel(sim, bi, observer);
        if (consumed || typing || textFocused()) return true;
    }
    if (!typing && !observer && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_Z)) {
        cancelDrawing(); board.undo(); return true;
    }
    if (observer || tool == DrawingTool::Select) return false;
    VectorND p(2);
    bool onScene = ren.screenToWorld(GetMouseX(), GetMouseY(), p);
    if (onScene) {
        int body = ren.bodyAt(GetMouseX(), GetMouseY(), sim);
        if (body >= 0 && tool != DrawingTool::Pencil && tool != DrawingTool::Eraser) p = sim.body(body).position();
    }
    if (!onScene) {
        if (dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) cancelDrawing();
        return false;
    }
    float wheel = GetMouseWheelMove();
    if (wheel != 0) ren.setScale(std::clamp(ren.scale() * std::pow(1.1, wheel), 0.1, 5.0));
    if (angleToBody) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int center = ren.bodyAt(GetMouseX(), GetMouseY(), sim);
            if (bi < 0 || center < 0 || center == bi || static_cast<std::size_t>(bi) >= sim.bodyCount()) {
                message = "Нажмите на другое тело — центр притяжения";
            } else {
                VectorND df = sim.body(center).position() - sim.body(bi).position();
                VectorND v = sim.body(bi).velocity() - sim.body(center).velocity();
                if (v.norm() < 1e-12) message = "Относительная скорость равна нулю: угол не определён";
                else {
                    draft = {DrawingTool::Protractor, {sim.body(bi).position(),
                        sim.body(bi).position() + v * (df.norm() * 0.35 / v.norm()), sim.body(center).position()}};
                    finishDrawing();
                    angleToBody = false;
                }
            }
        }
        return true;
    }
    if (tool == DrawingTool::Eraser) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) board.eraseAt(p, 9.0 / ren.viewCamera().zoom);
        return true;
    }
    if (secondStage) {
        draft.ps[2] = p;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) finishDrawing();
        return true;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        draft = {tool, tool == DrawingTool::Pencil ? std::vector<VectorND>{p} : std::vector<VectorND>{p, p}};
        dragging = true;
    }
    if (dragging) {
        if (tool == DrawingTool::Pencil) {
            if (draft.ps.size() < 4000 && (p - draft.ps.back()).norm() * ren.viewCamera().zoom > 2) draft.ps.push_back(p);
        } else draft.ps[1] = p;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (tool == DrawingTool::Ellipse || tool == DrawingTool::Protractor) {
                draft.ps.push_back(p); dragging = false; secondStage = true;
            } else finishDrawing();
        }
    }
    return true;
}

bool Laboratory::handlePanel(const Simulation& sim, int bi, bool observer) {
    int left = GetScreenWidth() - 370;
    if (clicked({static_cast<float>(left + 318), 78, 40, 28})) {
        openPanel(panel, sim, bi); return true;
    }
    if (panel == LabPanel::Notebook) {
        Rectangle box = noteBounds(), calc = expressionBounds();
        notes.handle(box, true);
        expression.handle(calc, false, 512);
        if (clicked({box.x, 116, 105, 28})) { notes.set(""); result.clear(); }
        if (clicked({box.x + 113, 116, 105, 28})) {
            SetClipboardText(notes.selected().empty() ? notes.text.c_str() : notes.selected().c_str());
        }
        if (clicked({box.x + 226, 116, 112, 28})) { notes.selectAll(); notes.focused = true; }
        bool compute = clicked({calc.x, calc.y + 48, 105, 28}) ||
            (expression.focused && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)));
        if (compute) {
            try { result = readableNumber(calculate(expression.text)); }
            catch (const std::exception& e) { result = e.what(); }
        }
        if (clicked({calc.x + 113, calc.y + 48, 105, 28})) {
            try {
                std::string value = readableNumber(calculate(expression.text));
                notes.caret = notes.anchor = notes.text.size();
                notes.insert((notes.text.empty() ? "" : "\n") + expression.text + " = " + value);
            } catch (const std::exception& e) { result = e.what(); }
        }
        if (clicked({calc.x + 226, calc.y + 48, 112, 28})) {
            if (!result.empty()) SetClipboardText(result.c_str());
        }
    } else if (panel == LabPanel::Reference) {
        if (GetMouseX() >= left && GetMouseY() >= 116) {
            auto lines = wrap(helpLines(), 330);
            int visible = std::max(1, (GetScreenHeight() - 152) / 22);
            helpScroll = std::clamp(helpScroll - static_cast<int>(GetMouseWheelMove() * 3), 0,
                                    std::max(0, static_cast<int>(lines.size()) - visible));
        }
    } else if (panel == LabPanel::Parameters) {
        if (GetMouseX() >= left && GetMouseY() >= 116) {
            parameterScroll = std::clamp(parameterScroll - static_cast<int>(GetMouseWheelMove() * 36),
                                         0, std::max(0, 678 - GetScreenHeight()));
        }
        if (editedBody != bi) fillParameters(sim, bi);
        if (!observer && bi >= 0 && static_cast<std::size_t>(bi) < sim.bodyCount() && GetMouseY() >= 116) {
            if (clicked({static_cast<float>(left + 16), 118.0f - parameterScroll, 163, 28}) ||
                clicked({static_cast<float>(left + 187), 118.0f - parameterScroll, 167, 28})) {
                bool next = GetMouseX() >= left + 187;
                if (next != polar) {
                    try {
                        double a = parseReadableNumber(fields[3].text);
                        double b = parseReadableNumber(fields[4].text);
                        double vx = polar ? a * std::cos(b * PI_VALUE / 180) : a;
                        double vy = polar ? a * std::sin(b * PI_VALUE / 180) : b;
                        fields[3].set(precise(next ? std::hypot(vx, vy) : vx));
                        fields[4].set(precise(next ? std::atan2(vy, vx) * 180 / PI_VALUE : vy));
                        polar = next;
                    } catch (const std::exception&) { message = "Сначала завершите ввод скорости"; }
                }
            }
            for (int ix = 0; ix < 5; ++ix) fields[ix].handle(fieldBounds(ix), false, 64);
            if (clicked({static_cast<float>(left + 16), 524.0f - parameterScroll, 338, 32})) command = LabCommand::ApplyParameters;
            if (clicked({static_cast<float>(left + 16), 564.0f - parameterScroll, 163, 28})) fillParameters(sim, bi);
            if (clicked({static_cast<float>(left + 187), 564.0f - parameterScroll, 167, 28})) command = LabCommand::CaptureInitial;
        }
    }
    return GetMouseX() >= left && GetMouseY() >= 64;
}

void Laboratory::drawToolbar(bool observer) const {
    Theme::surface(0, 64, 190, 42);
    button({6, 70, 72, 30}, "ТЕЛА", !toolsTab);
    button({83, 70, 101, 30}, "ПРИБОРЫ", toolsTab);
    if (!toolsTab) return;
    int bottom = GetScreenHeight() - 150;
    Theme::surface(0, 106, 190, bottom - 106);
    BeginScissorMode(0, 106, 190, bottom - 106);
    for (int ix = 0; ix < 7; ++ix) button({10, 112.0f + ix * 29 - toolScroll, 170, 25}, tools[ix],
                                        tool == static_cast<DrawingTool>(ix), !observer);
    float y = 321.0f - toolScroll;
    button({10, y, 81, 26}, "Отмена", false, !observer);
    button({99, y, 81, 26}, "Очистить", false, !observer);
    button({10, y + 34, 170, 26}, "Блокнот [B]", panel == LabPanel::Notebook);
    button({10, y + 68, 170, 26}, "Справка [F1]", panel == LabPanel::Reference);
    button({10, y + 102, 170, 26}, "Параметры тела", panel == LabPanel::Parameters);
    button({10, y + 136, 170, 26}, "Угол v к центру", angleToBody, !observer);
    Theme::fitText("Ctrl+Z — отменить", {12, y + 174, 166, 20}, 13, Theme::muted);
    Theme::fitText("Точки на телах: по центрам", {12, y + 198, 166, 20}, 12, Theme::muted);
    Theme::fitText("Колесо: прокрутка приборов", {12, y + 222, 166, 20}, 12, Theme::muted);
    EndScissorMode();
    int viewport = bottom - 106;
    int range = std::max(0, 457 - viewport);
    if (range > 0) {
        int height = std::max(20, viewport * viewport / 457);
        DrawRectangle(185, 108 + toolScroll * (viewport - height) / range, 3, height, Theme::accent);
    }
}

void Laboratory::drawPanel(const Simulation& sim, int bi, bool observer) const {
    int left = GetScreenWidth() - 370;
    Theme::surface(left, 64, 370, GetScreenHeight() - 64);
    DrawLine(left, 64, left, GetScreenHeight(), Theme::border);
    const char* title = panel == LabPanel::Notebook ? "БЛОКНОТ" :
                        panel == LabPanel::Reference ? "СПРАВОЧНИК" : "НАЧАЛЬНЫЕ УСЛОВИЯ";
    Theme::drawText(title, left + 16, 86, 18, Theme::text);
    button({static_cast<float>(left + 318), 78, 40, 28}, "X");
    if (panel == LabPanel::Notebook) {
        Rectangle box = noteBounds(), calc = expressionBounds();
        button({box.x, 116, 105, 28}, "Очистить");
        button({box.x + 113, 116, 105, 28}, "Копировать");
        button({box.x + 226, 116, 112, 28}, "Выделить всё");
        notes.draw(box, true);
        Theme::drawText("КАЛЬКУЛЯТОР: + - * / ^ sqrt pi", left + 16, static_cast<int>(calc.y - 25), 14, Theme::accent);
        expression.draw(calc, false);
        button({calc.x, calc.y + 48, 105, 28}, "Вычислить");
        button({calc.x + 113, calc.y + 48, 105, 28}, "В заметки");
        button({calc.x + 226, calc.y + 48, 112, 28}, "Копия ответа");
        Theme::fitText(result.empty() ? "Введите выражение и нажмите Enter" : result.c_str(),
                       {calc.x, calc.y + 86, 338, 25}, 16, Theme::text);
        Theme::fitText("Ctrl+A/C/X/V · Shift+стрелки · Home/End",
                       {calc.x, calc.y + 118, 338, 22}, 13, Theme::muted);
        Theme::fitText("Заметки сохраняются вместе с проектом",
                       {calc.x, calc.y + 144, 338, 22}, 13, Theme::muted);
    } else if (panel == LabPanel::Reference) {
        auto lines = wrap(helpLines(), 330);
        BeginScissorMode(left + 16, 118, 338, GetScreenHeight() - 154);
        for (int ix = helpScroll; ix < static_cast<int>(lines.size()); ++ix) {
            int y = 122 + (ix - helpScroll) * 22;
            if (y >= GetScreenHeight() - 36) break;
            Theme::drawText(lines[ix].c_str(), left + 16, y, 15, Theme::text);
        }
        EndScissorMode();
        Theme::drawText("Колесо мыши — прокрутка", left + 16, GetScreenHeight() - 20, 12, Theme::muted);
    } else {
        bool exists = bi >= 0 && static_cast<std::size_t>(bi) < sim.bodyCount();
        if (!exists) { Theme::drawText("Сначала выберите тело на карте", left + 16, 128, 16, Theme::muted); return; }
        BeginScissorMode(left, 116, 370, GetScreenHeight() - 116);
        button({static_cast<float>(left + 16), 118.0f - parameterScroll, 163, 28}, "VX / VY", !polar, !observer);
        button({static_cast<float>(left + 187), 118.0f - parameterScroll, 167, 28}, "Модуль / угол", polar, !observer);
        Theme::drawText("Применение задаёт новое начало опыта", left + 16, 158 - parameterScroll, 14, Theme::muted);
        const char* labels[] = {"Масса, т (можно млн, млрд, ...)", "X, ед. длины модели", "Y, ед. длины модели",
                                polar ? "Модуль скорости" : "VX", polar ? "Угол, градусы от +X к +Y" : "VY"};
        for (int ix = 0; ix < 5; ++ix) {
            auto box = fieldBounds(ix);
            std::string label = labels[ix];
            if (ix == 3 || (ix == 4 && !polar)) label += speedKmh ? ", км/ч" : ", м/с";
            Theme::drawText(label.c_str(), left + 16, static_cast<int>(box.y - 23), 14, Theme::accent);
        }
        button({static_cast<float>(left + 16), 524.0f - parameterScroll, 338, 32}, "ПРИМЕНИТЬ НАЧАЛЬНЫЕ УСЛОВИЯ", false, !observer);
        button({static_cast<float>(left + 16), 564.0f - parameterScroll, 163, 28}, "Из текущего тела", false, !observer);
        button({static_cast<float>(left + 187), 564.0f - parameterScroll, 167, 28}, "Начало здесь", false, !observer);
        Theme::fitText("Угол положителен по часовой стрелке экрана",
                       {static_cast<float>(left + 16), 608.0f - parameterScroll, 338, 22}, 13, Theme::muted);
        Theme::fitText("Размеры тел условные. r < 1: сглаженная сила.",
                       {static_cast<float>(left + 16), 634.0f - parameterScroll, 338, 22}, 13, Theme::muted);
        Theme::fitText("Закройте эту панель перед запуском времени.",
                       {static_cast<float>(left + 16), 656.0f - parameterScroll, 338, 22}, 13, Theme::muted);
        EndScissorMode();
        for (int ix = 0; ix < 5; ++ix) fields[ix].draw(fieldBounds(ix), false, 116);
    }
}

void Laboratory::draw(const Simulation& sim, int bi, bool observer) const {
    drawToolbar(observer);
    if (panel != LabPanel::None) drawPanel(sim, bi, observer);
}

void Laboratory::drawScene(Camera2D camera) const {
    auto screen = [&](const VectorND& p) { return GetWorldToScreen2D({static_cast<float>(p[0]), static_cast<float>(p[1])}, camera); };
    auto draw = [&](const Construction& d, bool preview) {
        auto points = d.outline();
        for (std::size_t ix = 1; ix < points.size(); ++ix) {
            Vector2 a = screen(points[ix - 1]), b = screen(points[ix]);
            if (!std::isfinite(a.x) || !std::isfinite(a.y) || !std::isfinite(b.x) || !std::isfinite(b.y)) continue;
            if ((d.tool == DrawingTool::Circle || d.tool == DrawingTool::Ellipse || d.tool == DrawingTool::Pencil) && ix % 3 == 0) continue;
            DrawLineEx(a, b, preview ? 2 : 1.5f, preview ? Theme::text : PREDICTED);
        }
        if (d.ps.empty()) return;
        Vector2 a = screen(d.ps[0]);
        DrawCircleLinesV(a, 4, PREDICTED);
        if (d.tool == DrawingTool::Protractor && d.ps.size() == 3) {
            Vector2 first = screen(d.ps[1]), last = screen(d.ps[2]);
            double start = std::atan2(first.y - a.y, first.x - a.x);
            double sweep = std::remainder(std::atan2(last.y - a.y, last.x - a.x) - start, 2 * PI_VALUE);
            double radius = std::min({30.0, std::hypot(first.x - a.x, first.y - a.y) * 0.4,
                                      std::hypot(last.x - a.x, last.y - a.y) * 0.4});
            Vector2 previous{static_cast<float>(a.x + radius * std::cos(start)),
                             static_cast<float>(a.y + radius * std::sin(start))};
            for (int ix = 1; ix <= 24; ++ix) {
                double angle = start + sweep * ix / 24;
                Vector2 next{static_cast<float>(a.x + radius * std::cos(angle)),
                             static_cast<float>(a.y + radius * std::sin(angle))};
                DrawLineEx(previous, next, 1, PREDICTED); previous = next;
            }
        }
        std::string label;
        if (d.ps.size() >= 2 && d.tool == DrawingTool::Ruler) {
            double l = (d.ps[1] - d.ps[0]).norm();
            label = "L = " + readableNumber(l) + " ед. = " + readableNumber(l * DisplayUnits::kilometersPerLengthUnit) + " км";
        } else if (d.ps.size() >= 2 && d.tool == DrawingTool::Circle) {
            label = "R = " + readableNumber((d.ps[1] - d.ps[0]).norm()) + " ед.";
        } else if (d.ps.size() >= 3 && d.tool == DrawingTool::Ellipse) {
            VectorND df = d.ps[1] - d.ps[0];
            double a = df.norm(), b = d.minorRadius();
            double angle = std::atan2(df[1], df[0]) * 180 / PI_VALUE;
            if (b > a) { std::swap(a, b); angle += 90; }
            label = "a = " + readableNumber(a) + "; b = " + readableNumber(b) +
                "; угол " + readableNumber(angle);
        } else if (d.ps.size() == 3 && d.tool == DrawingTool::Protractor) label = readableNumber(d.angle()) + " град.";
        if (!label.empty()) Theme::drawText(label.c_str(), static_cast<int>(a.x + 9), static_cast<int>(a.y + 8), 13, PREDICTED);
    };
    for (const auto& d : board.items()) draw(d, false);
    if (dragging || secondStage) draw(draft, true);
    int y = GetScreenHeight() - 175;
    Theme::drawText("Пунктир: ваш прогноз  ·  Красный след: движение", 202, y, 12, Theme::muted);
    if (tool != DrawingTool::Select) {
        const char* hint = angleToBody ? "Нажмите на тело-центр; угол по относительной скорости" : secondStage ? (tool == DrawingTool::Ellipse ? "Щелчок: малая полуось; Esc: отмена" :
            "Щелчок: второй луч; Esc: отмена") : tool == DrawingTool::Ellipse ?
            "Эллипс: потяните от центра к большой полуоси" : tool == DrawingTool::Protractor ?
            "Угол: потяните от вершины вдоль первого луча" : tools[static_cast<int>(tool)];
        Theme::drawText(hint, 202, 80, 14, PREDICTED);
    }
}
