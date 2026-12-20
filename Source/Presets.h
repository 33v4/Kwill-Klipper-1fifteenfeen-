#pragma once

#include <array>

namespace kwilm
{

// Values are in the same units as the plugin parameters:
//   height   dB (0..30)         flatTop dB (-24..0)
//   fade     % (0..100)         edge    % (0..100)       mix % (0..100)
//   curve    0 = Tanh, 1 = Cubic, 2 = Arctan
//   os       0 = Off, 1 = 2x, 2 = 4x, 3 = 8x
struct Preset
{
    const char* name;
    float height, flatTop, fade, edge, mix;
    int curve, os;
};

inline constexpr std::array<Preset, 13> kPresets {{
    { "Murfee",          8.0f, -0.5f, 55.0f, 15.0f, 100.0f, 0, 2 },
    { "High Top",       12.0f, -0.2f, 25.0f,  0.0f, 100.0f, 0, 2 },
    { "Low Fade",        4.0f, -0.3f, 80.0f,  0.0f, 100.0f, 2, 2 },
    { "Mid Fade",        6.0f, -0.3f, 60.0f,  0.0f, 100.0f, 0, 2 },
    { "Line Up",         9.0f, -0.3f,  6.0f,  0.0f, 100.0f, 1, 3 },
    { "Edge Up",         8.0f, -0.4f, 45.0f, 60.0f, 100.0f, 0, 2 },
    { "Waves",          18.0f, -0.5f, 35.0f, 25.0f, 100.0f, 0, 3 },
    { "Drum Bus Shave",  7.0f, -1.0f, 40.0f, 10.0f,  70.0f, 1, 2 },
    { "808 Block",      11.0f, -0.5f, 65.0f, 20.0f, 100.0f, 2, 2 },
    { "Master Taper",    3.0f, -0.3f, 85.0f,  0.0f, 100.0f, 0, 3 },
    { "Parallel Crop",  15.0f, -0.5f, 30.0f,  0.0f,  45.0f, 0, 2 },
    { "Vocal Brush",     3.0f, -1.0f, 90.0f,  5.0f,  55.0f, 2, 2 },
    { "Clean Slate",     0.0f,  0.0f, 50.0f,  0.0f, 100.0f, 0, 2 },
}};

} // namespace kwilm
