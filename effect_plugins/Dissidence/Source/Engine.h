#pragma once
#include "Circuit.h"
#include <juce_dsp/juce_dsp.h>

namespace diss
{
class Engine
{
    using OS=juce::dsp::Oversampling<float>;
    using Block=juce::dsp::AudioBlock<float>;
    OS os{2,2,OS::filterHalfBandFIREquiripple,true,true};
    struct Channel
    {
        Preamp direct,high;
        Detector detector;
        OutputStage out;
    } channels[2];
    struct Delayed { float dry=0,native=0; Envelope env; };
    struct Frame
    {
        Settings values;
        Delayed aligned[2];
    };
    std::vector<Frame> scratch;
    std::vector<std::array<Delayed,2>> delay;
    size_t cursor=0;
    FrontTuning normal,high;
    BackTuning back;
    float rate=48000;
    juce::SmoothedValue<float> controls[count];
    int warmup=0;
    float inPeak=0,outPeak=0;

    float scale(int id,float v) const
    {
        switch (id)
        {
            case inputTrim: case outputTrim: case bass: case mid: case treble: case threshold:
                return juce::Decibels::decibelsToGain(v);
            case gain: return juce::Decibels::decibelsToGain(2+3.45f*v);
            case grip: return juce::Decibels::decibelsToGain(-.9f*v);
            case master: return v*.2f;
            case impact: return v*.05849f;
            case mic: return v*.01f;
            case releaseMs: return 1-std::exp(-4605.f/(v*rate));
            default: return v;
        }
    }

    void setTargets(const Settings& s,bool snap)
    {
        for (int i=0;i<count;++i)
        {
            const float v=scale(i,s[i]);
            auto& ramp=controls[i];
            if (snap) { ramp.setCurrentAndTargetValue(v); continue; }
            if (i==oversampling && v!=ramp.getTargetValue())
            {
                // Both paths are live while fading. Reversing a fade must
                // keep their histories, even during repeated automation.
                warmup=0;
                if (!ramp.isSmoothing())
                {
                    if (v>0) os.reset();
                    for (auto& c:channels) (v>0?c.high:c.direct)=Preamp{};
                    warmup=int(rate*.006f)+2*latencySamples();
                }
                if (v==ramp.getCurrentValue()) ramp.setCurrentAndTargetValue(v);
            }
            ramp.setTargetValue(v);
        }
    }

    void chunk(Block block)
    {
        const int n=(int)block.getNumSamples(), nc=(int)block.getNumChannels();
        auto& quality=controls[oversampling];
        const bool runNative=quality.isSmoothing() || quality.getCurrentValue()==0;
        const bool runHigh=quality.isSmoothing() || quality.getCurrentValue()==1;
        for (int i=0;i<n;++i)
        {
            auto& f=scratch[i];
            auto& s=f.values;
            for (int k=0;k<count;++k)
                s[k]=(k==oversampling && warmup>0)?quality.getCurrentValue():controls[k].getNextValue();
            if (warmup>0) --warmup;
            for (int c=0;c<nc;++c)
            {
                auto& ch=channels[c];
                float& x=block.getChannelPointer(c)[i];
                if (!std::isfinite(x)) x=0;
                auto& d=delay[cursor][c];
                f.aligned[c]=d;
                d.dry=x;
                x=std::clamp(x,-8.f,8.f)*s[inputTrim];
                inPeak=std::max(inPeak,std::abs(x));
                d.env=ch.detector.run(x,s,back);
                if (runNative) d.native=ch.direct.run(x,s,normal);
            }
            if (++cursor==delay.size()) cursor=0;
        }
        if (runHigh)
        {
            auto up=os.processSamplesUp(block);
            for (int c=0;c<nc;++c)
            {
                float* data=up.getChannelPointer(c);
                for (int i=0;i<4*n;++i)
                    data[i]=channels[c].high.run(data[i],scratch[i/4].values,high);
            }
            os.processSamplesDown(block);
        }
        for (int i=0;i<n;++i)
        {
            const auto& f=scratch[i];
            const auto& s=f.values;
            const Tune mids(s[freq],.98f,rate);
            for (int c=0;c<nc;++c)
            {
                float& x=block.getChannelPointer(c)[i];
                const auto& d=f.aligned[c];
                if (runNative) x=runHigh?blend(d.native,x,s[oversampling]):d.native;
                x=blend(d.dry,channels[c].out.run(x,s,mids,back,d.env),s[power]);
                outPeak=std::max(outPeak,std::abs(x));
            }
        }
    }
public:
    void prepare(float sr,int maxBlock,const Settings& s)
    {
        rate=std::max(sr,16000.f);
        normal=FrontTuning(rate);
        high=FrontTuning(rate*4);
        back=BackTuning(rate);
        scratch.resize(std::clamp(maxBlock,64,2048));
        os.initProcessing(scratch.size());
        delay.resize(juce::roundToInt(os.getLatencyInSamples()));
        for (auto& r:controls) r.reset(rate,.015);
        reset(s);
    }
    void reset(const Settings& s)
    {
        for (auto& c:channels) c=Channel{};
        for (auto& d:delay) d={};
        cursor=0;
        warmup=0;
        inPeak=outPeak=0;
        os.reset();
        setTargets(s,true);
    }
    void process(juce::AudioBuffer<float>& buffer,const Settings& s)
    {
        juce::ScopedNoDenormals guard;
        inPeak=outPeak=0;
        if (delay.empty() || buffer.getNumChannels()<1 || buffer.getNumChannels()>2) return;
        setTargets(s,false);
        Block block(buffer);
        for (size_t i=0;i<block.getNumSamples();i+=scratch.size())
            chunk(block.getSubBlock(i,std::min(scratch.size(),block.getNumSamples()-i)));
    }
    int latencySamples() const { return (int)delay.size(); }
    double tailSeconds() const { return .25; }
    float inputPeak() const { return inPeak; }
    float outputPeak() const { return outPeak; }
};
}
