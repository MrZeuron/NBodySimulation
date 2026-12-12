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

    inline bool& trails() {
        static bool enabled = true;
        return enabled;
    }

    inline bool& labels() {
        static bool enabled = true;
        return enabled;
    }

    inline bool& effects() {
        static bool enabled = true;
        return enabled;
    }

    inline void reset() {
        kilometersPerHour() = false;
        grid2D() = true;
        trails() = true;
        labels() = true;
        effects() = true;
    }

}
