#include "WindowSetup.h"
#include <algorithm>
#include <cmath>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

WindowSize WindowSetup::fitToWorkArea(int workWidth, int workHeight) {
    if (workWidth <= 0 || workHeight <= 0) return {1280, 720};

    const int availableWidth = std::max(640, workWidth - (workWidth >= 1200 ? 48 : 24));
    const int availableHeight = std::max(400, workHeight - (workHeight >= 800 ? 64 : 24));
    const double sc = std::min({1.0, availableWidth / 1440.0,
                                availableHeight / 810.0});
    return {std::min(availableWidth, static_cast<int>(std::lround(1440.0 * sc))),
            std::min(availableHeight, static_cast<int>(std::lround(810.0 * sc)))};
}

WindowSize WindowSetup::desktopSize() {
#ifdef _WIN32
    RECT workArea{};
    if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0)) {
        return fitToWorkArea(workArea.right - workArea.left,
                             workArea.bottom - workArea.top);
    }
    return fitToWorkArea(GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
#else
    return {1280, 720};
#endif
}

void WindowSetup::showStartupError() {
#ifdef _WIN32
    MessageBoxW(nullptr,
                L"Не удалось открыть графическое окно. Проверьте разрешение экрана "
                L"и обновите драйвер видеокарты.",
                L"Симулятор небесных тел", MB_OK | MB_ICONERROR);
#endif
}
