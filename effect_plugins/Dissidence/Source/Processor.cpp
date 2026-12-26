#include "Processor.h"

namespace diss
{
using namespace juce;

static State::ParameterLayout makeLayout()
{
    State::ParameterLayout result;
    for (int i=0;i<count;++i)
    {
        const auto& d=defs[i];
        ParameterID id{d.id,1};
        if (d.kind==Kind::toggle)
            result.add(std::make_unique<AudioParameterBool>(id,d.name,d.initial>.5f));
        else if (d.kind==Kind::choice)
            result.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Off","4x"},int(d.initial)));
        else
        {
            NormalisableRange<float> range(d.min,d.max,d.step);
            if (i==freq)
            {
                range=NormalisableRange<float>(d.min,d.max,
                    [](float a,float b,float t){ return a*std::pow(b/a,t); },
                    [](float a,float b,float x){ return std::log(x/a)/std::log(b/a); },
                    [](float a,float b,float x){ return std::clamp(std::round(x),a,b); });
                range.interval=d.step;
            }
            result.add(std::make_unique<AudioParameterFloat>(id,d.name,range,d.initial,
                        AudioParameterFloatAttributes().withLabel(d.unit)));
        }
    }
    return result;
}

Processor::Processor() : AudioProcessor(BusesProperties()
    .withInput("Input",AudioChannelSet::stereo(),true)
    .withOutput("Output",AudioChannelSet::stereo(),true)),state(*this,nullptr,"Dissidence",makeLayout())
{
    for (int i=0;i<count;++i) raw[i]=state.getRawParameterValue(defs[i].id);
}

Settings Processor::settings() const
{
    Settings s{};
    for (int i=0;i<count;++i)
    {
        const auto& d=defs[i];
        auto x=raw[i]->load(std::memory_order_relaxed);
        s[i]=std::isfinite(x)?std::clamp(x,d.min,d.max):d.initial;
    }
    return s;
}

bool Processor::isBusesLayoutSupported(const BusesLayout& b) const
{
    const auto out=b.getMainOutputChannelSet();
    return out==b.getMainInputChannelSet() && (out==AudioChannelSet::mono() || out==AudioChannelSet::stereo());
}

void Processor::prepareToPlay(double sr,int n)
{
    engine.prepare(float(sr),n,settings());
    setLatencySamples(engine.latencySamples());
    meters.input=meters.output=0;
}

void Processor::reset()
{
    engine.reset(settings());
    meters.input=meters.output=0;
}

void Processor::run(AudioBuffer<float>& b,bool bypassed)
{
    auto s=settings();
    if (bypassed) s[power]=0;
    engine.process(b,s);
    if (engine.inputPeak()>meters.input.load()) meters.input.store(engine.inputPeak());
    if (engine.outputPeak()>meters.output.load()) meters.output.store(engine.outputPeak());
}
void Processor::processBlock(AudioBuffer<float>& b,MidiBuffer&) { run(b,false); }
void Processor::processBlockBypassed(AudioBuffer<float>& b,MidiBuffer&) { run(b,true); }

void Processor::getStateInformation(MemoryBlock& data)
{
    if (auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,data);
}
void Processor::setStateInformation(const void* data,int size)
{
    if (auto xml=getXmlFromBinary(data,size); xml && xml->hasTagName(state.state.getType()))
        state.replaceState(ValueTree::fromXml(*xml));
}

class Editor final : public AudioProcessorEditor
{
    Panel panel;
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p),panel(p.state,p.meters)
    {
        addAndMakeVisible(panel);
        setResizable(true,true);
        setResizeLimits(812,434,1740,930);
        getConstrainer()->setFixedAspectRatio(double(Panel::width)/Panel::height);
        setSize(Panel::width,Panel::height);
    }
    void resized() override { panel.setBounds(getLocalBounds()); }
};
AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new diss::Processor(); }
