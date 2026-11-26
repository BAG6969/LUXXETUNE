#pragma once
#include <vector>

namespace luxx
{
struct Preset { const char* name; int scale; int mode; float speed, humanize, strength, formant, mix; };

inline const std::vector<Preset>& presetTable()
{
    // scale: 0 chromatic 1 major 2 minor 3 custom | mode: 0 natural 1 robotic
    static const std::vector<Preset> t = {
        { "Natural Vocal",     0, 0, 55.f, 40.f, 100.f,  0.0f, 100.f },
        { "Transparent Lead",  0, 0, 35.f, 60.f,  90.f,  0.0f, 100.f },
        { "Subtle Cleanup",    0, 0, 20.f, 50.f,  60.f,  0.0f, 100.f },
        { "Modern Pop",        0, 0, 80.f, 15.f, 100.f,  0.0f, 100.f },
        { "Hard Tune",         0, 0, 97.f,  0.f, 100.f,  0.0f, 100.f },
        { "Trap Melody (Minor)", 2, 0, 92.f, 5.f, 100.f, 0.0f, 100.f },
        { "Robot",             0, 1, 100.f, 0.f, 100.f,  0.0f, 100.f },
        { "Gender Shift Up",   0, 0, 55.f, 40.f, 100.f,  3.5f, 100.f },
        { "Deep Voice",        0, 0, 55.f, 40.f, 100.f, -3.5f, 100.f },
    };
    return t;
}
}
