#pragma once
#include <array>

namespace luxx
{
enum Scale { Chromatic = 0, Major, Minor, Custom };

inline void buildMask (int key, int scale, const std::array<bool, 12>& custom, std::array<bool, 12>& mask)
{
    static const int majorSet[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int minorSet[7] = { 0, 2, 3, 5, 7, 8, 10 };
    mask.fill (false);
    switch (scale)
    {
        case Chromatic: mask.fill (true); break;
        case Major:     for (int i : majorSet) mask[(size_t) ((key + i) % 12)] = true; break;
        case Minor:     for (int i : minorSet) mask[(size_t) ((key + i) % 12)] = true; break;
        default:        mask = custom; break;
    }
}

inline const char* noteName (int pc)
{
    static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n[((pc % 12) + 12) % 12];
}
}
