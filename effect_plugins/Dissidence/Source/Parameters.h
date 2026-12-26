#pragma once
#include <array>

namespace diss
{
enum Control
{
    power, inputTrim, gain, grip, bass, mid, freq, treble, impact, master,
    gateOn, threshold, releaseMs, cabOn, mic, outputTrim, oversampling, count
};
enum class Kind { number, toggle, choice };
struct Definition
{
    const char* id;
    const char* name;
    float min, max, step, initial;
    const char* unit;
    const char* description;
    Kind kind = Kind::number;
};
inline constexpr Definition defs[] {
    {"power", "Power", 0,1,1,1, "", "Turn off for latency-aligned dry audio.", Kind::toggle},
    {"inputTrim", "Input Trim", -24,24,.1f,0, "dB", "Adjust DI level before the detector and preamp."},
    {"gain", "Gain", 0,10,.1f,6.2f, "", "Increase drive into the first clipping stage."},
    {"grip", "Grip", 0,10,.1f,5.5f, "", "Reduce lows before distortion for tighter picking."},
    {"bass", "Bass", -12,12,.1f,1, "dB", "Cut or boost low end after distortion."},
    {"mid", "Mid", -12,12,.1f,-2, "dB", "Cut or boost the selected midrange band."},
    {"freq", "Mid Frequency", 300,1600,1,600, "Hz", "Sweep the centre of the Mid control."},
    {"treble", "Treble", -12,12,.1f,1, "dB", "Cut or boost the treble shelf."},
    {"impact", "Impact", 0,10,.1f,4, "", "Add a brief low-mid boost to attacks. Zero disables it."},
    {"master", "Master", 0,10,.1f,5, "", "Drive the power stage. Zero mutes the amp."},
    {"gateOn", "Gate Enabled", 0,1,1,0, "", "Enable the DI-keyed noise gate before the cabinet.", Kind::toggle},
    {"threshold", "Gate Threshold", -90,-20,.1f,-58, "dB", "Raise to reject louder background noise."},
    {"releaseMs", "Gate Release", 20,500,1,100, "ms", "Increase for slower gate closure."},
    {"cabOn", "Cab Enabled", 0,1,1,1, "", "Disable the closed 4x12 for an external cabinet.", Kind::toggle},
    {"mic", "Mic Position", 0,100,1,35, "%", "Move the microphone from centre (bright) to edge (dark)."},
    {"outputTrim", "Output Trim", -36,12,.1f,0, "dB", "Set level after the cabinet."},
    {"oversampling", "Oversampling", 0,1,1,0, "", "Run the preamp at host rate or four times host rate.", Kind::choice}
};
static_assert(std::size(defs) == count);
using Settings = std::array<float, count>;
inline constexpr Settings defaults()
{
    Settings s{};
    for (int i=0; i<count; ++i) s[i]=defs[i].initial;
    return s;
}

struct Preset
{
    const char* name;
    std::array<float, master-gain+1> knobs;
    float position;
};
inline constexpr Preset presets[] {
    {"Civil Unrest",   {6.2,5.5, 1,-2, 600, 1,4,5},35},
    {"Blunt Force",    {6.6,4, 2.5,-3, 740, 0,8,4.6},47},
    {"Rapid Dissent",  {5.3,8, .5,1, 1150, 2,2,5.2},29},
    {"Concrete Tomb",  {7.5,3.5, 2,-5, 540, 2,3,4.5},56},
    {"Open Wound",     {5.6,6, 0,3, 930,-1,1,4.8},42},
    {"Bare Circuit",   {6.2,5.5, 1,-2, 600, 1,0,5},35}
};
}
