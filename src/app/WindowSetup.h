#pragma once

struct WindowSize {
    int width;
    int height;
};

namespace WindowSetup {
    WindowSize fitToWorkArea(int workWidth, int workHeight);
    WindowSize desktopSize();
    void showStartupError();
}
