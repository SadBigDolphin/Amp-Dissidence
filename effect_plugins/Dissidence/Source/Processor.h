#pragma once
#include "Panel.h"
#include "Engine.h"

namespace diss
{
class Processor final : public juce::AudioProcessor
{
public:
    Processor();
    State state;
    Meters meters;
    Settings settings() const;
    void prepareToPlay(double,int) override;
    void reset() override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    const juce::String getName() const override { return JucePlugin_Name; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return engine.tailSeconds(); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
private:
    Engine engine;
    std::array<std::atomic<float>*,count> raw{};
    void run(juce::AudioBuffer<float>&,bool);
};
}
