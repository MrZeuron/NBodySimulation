#pragma once

namespace ViewSettings {
    inline bool& kilometersPerHour() {
        static bool enabled = false;
        return enabled;
    }

    inline bool& grid2D() {
        static bool enabled = true;
        return enabled;
    }

    inline bool& grid3D() {
        static bool enabled = true;
        return enabled;
    }
}
