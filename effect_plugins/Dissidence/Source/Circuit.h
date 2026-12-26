#pragma once
#include "Parameters.h"
#include <algorithm>
#include <cmath>

namespace diss
{
inline float pole(float hz,float sr) { return 1-std::exp(-6.2831853f*hz/sr); }
inline float blend(float a,float b,float t) { return (1-t)*a+t*b; }
struct Pole
{
    float z=0;
    float low(float x,float a) { return z+=a*(x-z); }
    float high(float x,float a) { return x-low(x,a); }
};

// TPT state-variable filter, with a unity-gain band output.
struct Tune
{
    float a,b,c,k;
    Tune(float hz=1000,float q=1,float sr=48000)
    {
        const float g=std::tan(3.14159265f*std::min(.44f,hz/sr));
        k=1/q;
        a=1/(1+g*(g+k));
        b=g*a;
        c=g*b;
    }
};
struct Filter
{
    float v1=0,v2=0;
    struct Result { float low,band,high; };
    Result run(float x,const Tune& t)
    {
        float diff=x-v2;
        float b=t.a*v1+t.b*diff;
        float l=v2+t.b*v1+t.c*diff;
        v1=2*b-v1;
        v2=2*l-v2;
        return {l,t.k*b,x-t.k*b-l};
    }
};

struct FrontTuning
{
    float coupling,gripLow,bright,block;
    Tune input,edge,interstage;
    explicit FrontTuning(float sr=48000)
        : coupling(pole(40,sr)),gripLow(pole(150,sr)),bright(pole(1650,sr)),block(pole(73,sr)),
          input(8700,.69f,sr),edge(1480,.85f,sr),interstage(5950,.67f,sr) {}
};

struct Preamp
{
    Pole coupling,gripLow,bright,block;
    Filter input,edge,interstage;
    float run(float x,const Settings& s,const FrontTuning& t)
    {
        x=input.run(coupling.high(x,t.coupling),t.input).low;
        x+=gripLow.low(x,t.gripLow)*(s[grip]-1);
        x+=.74f*bright.high(x,t.bright);
        x*=s[gain];
        // Soft input compression followed by a firmer, rounded limiting knee.
        x/=std::sqrt(1+x*x);
        x=block.high(x,t.block);
        x+=.63f*edge.run(x,t.edge).band;
        x=3.65f*interstage.run(x,t.interstage).low;
        const float over=std::max(0.f,std::abs(x)-.62f);
        const float knee=.38f*over/(.38f+over);
        return std::clamp(x,-.62f,.62f)+std::copysign(knee,x);
    }
};

struct BackTuning
{
    float bassPole,air,dc,detLow,slow,fast,decay,open,peakFall,micPole;
    Tune thump,cut,resonance,hollow,cone,notch,attack,fizz,roll1,roll2;
    explicit BackTuning(float sr=48000)
        : bassPole(pole(155,sr)),air(pole(2450,sr)),dc(pole(29,sr)),detLow(pole(235,sr)),
          slow(pole(4,sr)),fast(pole(62,sr)),decay(pole(4.55f,sr)),open(pole(510,sr)),
          peakFall(std::exp(-1/(.010f*sr))),micPole(pole(2300,sr)),
          thump(160,.92f,sr),cut(74,.73f,sr),resonance(112,1.5f,sr),hollow(400,1.3f,sr),
          cone(1520,1.6f,sr),notch(2130,3.2f,sr),attack(3320,2.1f,sr),fizz(4700,3.3f,sr),
          roll1(5480,.78f,sr),roll2(6450,.58f,sr) {}
};

struct Envelope
{
    float punch=0,gate=0;
};
struct Detector
{
    Pole low,fast,slow;
    float punch=0,peak=0,gate=0;
    Envelope run(float x,const Settings& s,const BackTuning& t)
    {
        const float weight=std::abs(low.low(x,t.detLow));
        const float onset=fast.low(weight,t.fast);
        const float body=slow.low(weight,t.slow);
        // Reject the normal ripple of a sustained low string. A new attack
        // can retrigger the envelope, but can never stack multiple boosts.
        const float target=std::clamp((onset-1.6f*body)*16.f,0.f,1.f);
        punch+= (target-punch)*(target>punch?t.fast:t.decay);
        peak=std::max(std::abs(x),peak*t.peakFall);
        const bool active=peak>s[threshold]*(gate>.5f?.65f:1.f);
        gate+=((active?1.f:0.f)-gate)*(active?t.open:s[releaseMs]);
        return {punch,gate};
    }
};

struct Cabinet
{
    Filter cut,resonance,hollow,cone,notch,attack,fizz,roll1,roll2;
    Pole offAxis;
    float run(float x,float position,const BackTuning& t)
    {
        x=cut.run(x,t.cut).high;
        x+=.58f*resonance.run(x,t.resonance).band;
        x-=.36f*hollow.run(x,t.hollow).band;
        x+=.32f*cone.run(x,t.cone).band;
        x-=.56f*notch.run(x,t.notch).band;
        x+=(.82f-.67f*position)*attack.run(x,t.attack).band;
        x-=.47f*fizz.run(x,t.fizz).band;
        x-=.86f*position*offAxis.high(x,t.micPole);
        return roll2.run(roll1.run(x,t.roll1).low,t.roll2).low;
    }
};
struct OutputStage
{
    Pole dc,bassShelf,air;
    Filter mids,thump;
    Cabinet cabinet;
    float run(float x,const Settings& s,const Tune& midTune,const BackTuning& t,Envelope env)
    {
        x=dc.high(x,t.dc);
        x+=(s[bass]-1)*bassShelf.low(x,t.bassPole);
        x+=(s[mid]-1)*mids.run(x,midTune).band;
        x+=(s[treble]-1)*air.high(x,t.air);
        x*=s[master];
        x=.245f*x/std::sqrt(1+.12f*x*x);
        x+=s[impact]*env.punch*thump.run(x,t.thump).band;
        x*=blend(1,env.gate,s[gateOn]);
        return blend(x,cabinet.run(x,s[mic],t),s[cabOn])*s[outputTrim];
    }
};
}
