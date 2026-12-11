#pragma once

// Описание внешнего вида без зависимости от графической библиотеки.
struct BodyColor {
    int cr;
    int cg;
    int cb;
};

// Каждое название обозначает один способ оформления поверхности.
enum SurfaceStyle {
    Plain,
    Rocky,
    Banded,
    Cratered,
    Irregular,
    Dark
};

struct Appearance {
    char sym = 'o';
    BodyColor col = {200, 200, 200};
    double r = 0.5;
    double gl = 0.0;
    SurfaceStyle surface = SurfaceStyle::Plain;
};
