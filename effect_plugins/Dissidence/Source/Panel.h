#pragma once
#include "Parameters.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace diss
{
using State=juce::AudioProcessorValueTreeState;
struct Meters { std::atomic<float> input{0},output{0}; };
class Panel final : public juce::Component
{
public:
    static constexpr int width=1160,height=620;
    Panel(State&,Meters&);
    ~Panel() override;
    void resized() override;
private:
    struct Surface;
    std::unique_ptr<Surface> surface;
};
}
