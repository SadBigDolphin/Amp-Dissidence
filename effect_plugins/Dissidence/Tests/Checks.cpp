#include "../Source/Processor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>


using namespace juce;
using namespace diss;
using Buffer=AudioBuffer<float>;
static constexpr int sr=48000;
static void check(bool ok,String msg)
{
    if (!ok) throw std::runtime_error(msg.toStdString());
}
static void manifest(Processor& p)
{
    auto doc=JSON::parse(File::getCurrentWorkingDirectory().getChildFile("effect_plugins/Dissidence/parameters.json"));
    auto* list=doc["parameters"].getArray();
    check(list && list->size()==p.getParameters().size() && list->size()==diss::count
        && doc["plugin"].toString()==p.getName() && doc["version"].toString()==JucePlugin_VersionString,"Manifest");
    StringArray names;
    auto near=[](float a,float b){return std::abs(a-b)<.0001f;};
    for (int i=0;i<list->size();++i)
    {
        auto& row=list->getReference(i);
        auto* q=p.state.getParameter(row["id"].toString());
        check(q && p.getParameters()[i]==q && q->getName(100)==row["name"].toString(),"Order or ID");
        auto name=q->getName(100);
        if (i==freq)
        {
            check(row["normalization"]=="logarithmic" && q->convertFrom0to1(.5f)==693,"Freq midpoint");
            for (auto& example:*row["examples"].getArray())
                check(q->convertFrom0to1(example["t"])==float(example["hz"]),"Freq mapping");
        }
        check(q->isAutomatable() && !names.contains(name,true) && row["description"].toString().isNotEmpty(),name);
        names.add(name);
        auto range=q->getNormalisableRange();
        check(near(q->convertFrom0to1(q->getDefaultValue()),float(row["default"])),name+" default");
        if (auto* choices=row["choices"].getArray())
        {
            check(row["type"]=="choice" && q->getNumSteps()==choices->size(),name);
            for (int j=0;j<choices->size();++j)
            {
                float v=float(j)/(choices->size()-1);
                check(q->getText(v,100)==(*choices)[j].toString() && near(q->convertFrom0to1(v),float(j)),name);
            }
        }
        else if (row["type"]=="bool") check(dynamic_cast<AudioParameterBool*>(q)!=nullptr,name);
        else check(row["type"]=="float" && near(range.start,row["min"]) && near(range.end,row["max"])
            && near(range.interval,row["step"]) && near(range.skew,row["skew"]) && q->getLabel()==row["unit"].toString(),name);
        for (float v:{0.f,.5f,1.f})
        {
            auto x=q->convertFrom0to1(v);
            check(near(q->convertFrom0to1(q->convertTo0to1(x)),x),name+" normalisation");
        }
    }
    std::cout << names.size() << " parameters verified\n";
}
static void wav(File path,const Buffer& data)
{
    auto file=path.createOutputStream();
    check(file && file->setPosition(0) && file->truncate().wasOk(),"WAV path");
    std::unique_ptr<OutputStream> stream(std::move(file));
    auto w=WavAudioFormat().createWriterFor(stream,AudioFormatWriterOptions()
        .withSampleRate(sr).withNumChannels(data.getNumChannels()).withBitsPerSample(24));
    check(w && w->writeFromAudioSampleBuffer(data,0,data.getNumSamples()),"WAV");
}

static void writeParam(Processor& p,int id,float v)
{
    auto* q=p.state.getParameter(defs[id].id);
    q->setValueNotifyingHost(q->convertTo0to1(v));
}
static void checkState(File out)
{
    Processor a,b;
    manifest(a);
    a.prepareToPlay(sr,64);
    b.prepareToPlay(sr,64);
    check(a.settings()[oversampling]==0,"OS default");
    {
        std::unique_ptr<AudioProcessorEditor> ed(a.createEditor());
        ed->setVisible(true);
        FileOutputStream stream(out.getChildFile("Dissidence.png"));
        stream.setPosition(0);
        stream.truncate();
        check(PNGImageFormat().writeImageToStream(ed->createComponentSnapshot(ed->getLocalBounds()),stream),"PNG");
        auto* os=dynamic_cast<Button*>(ed->getComponentAt(720,26));
        check(os && os->getName()=="Oversampling","OS button");
        os->setToggleState(true,sendNotificationSync);
        check(a.settings()[oversampling]==1,"OS attachment");
        auto* dial=dynamic_cast<Slider*>(ed->getComponentAt(580,409));
        check(dial && dial->getName()=="Mid Frequency","Frequency slider");
        dial->setValue(1094,sendNotificationSync);
        check(a.settings()[freq]==1094,"Slider attachment");
    }
    writeParam(a,gain,9.1f);
    writeParam(a,gateOn,1);
    writeParam(a,cabOn,0);
    auto values=a.settings();
    MemoryBlock saved;
    a.getStateInformation(saved);
    a.reset();
    check(a.settings()==values && a.settings()[oversampling]==1,"Reset");
    auto original=b.settings();
    check(original[oversampling]==0 && original[cabOn]==1,"Instance isolation");
    b.setStateInformation(saved.getData(),int(saved.getSize()));
    b.prepareToPlay(44100,128);
    b.reset();
    check(b.settings()==values,"Restore after prepare");
    writeParam(b,gain,2);
    b.reset();
    check(a.settings()==values,"Two processors");
    std::unique_ptr<AudioProcessorEditor> ed(a.createEditor());
    ed->setVisible(true);
    auto* knob=dynamic_cast<Slider*>(ed->getComponentAt(112,409));
    check(knob && std::abs(knob->getValue()-9.1)<.001,"Closed-editor automation");
    ed->setSize(812,434);
    check(dynamic_cast<Slider*>(ed->getComponentAt(78,286))==knob,"Scaled hit testing");
    std::cout<<"Panel, automation, independent state and recall OK\n";
}

static void checkAudio()
{
    Engine a,b;
    auto s=defaults();
    a.prepare(sr,32,s);
    b.prepare(sr,257,s);
    const int delay=a.latencySamples();
    Buffer buf(2,1024),ref(2,1024);
    for (int os:{0,1,0})
    {
        s[oversampling]=float(os);
        s[power]=0;
        buf.clear();
        a.process(buf,s); // settle the bypass fade
        buf.clear();
        buf.setSample(0,0,.25f);
        a.process(buf,s);
        for (int i=0;i<1024;++i)
            check(buf.getSample(0,i)==(i==delay?.25f:0),"Dry latency");
        s[power]=1;
        a.reset(s);
        b.reset(s);
        for (int block=0;block<4;++block)
        {
            buf.clear();
            for (int i=0;i<1024;++i)
                buf.setSample(0,i,.08f*std::sin(.016f*(i+1024*block)));
            ref.makeCopyOf(buf);
            a.process(buf,s);
            b.process(ref,s);
            check(buf.getMagnitude(0,0,1024)>.01f && buf.getMagnitude(1,0,1024)==0,"Signal or leakage");
            for (int i=0;i<1024;++i)
                check(std::abs(buf.getSample(0,i)-ref.getSample(0,i))<.0001f,"Chunk invariance");
        }
    }
    for (int j=0;j<200;++j)
    {
        s[oversampling]=float(j%2);
        buf.setSize(2,1+(j*73)%1024,false,false,true);
        buf.clear();
        buf.setSample(0,0,j%3?.25f:std::numeric_limits<float>::quiet_NaN());
        a.process(buf,s);
        for (int i=0;i<buf.getNumSamples();++i)
            check(std::isfinite(buf.getSample(0,i)) && std::abs(buf.getSample(0,i))<1.5,"OS transitions");
    }
    // A low sustained signal must not open the gate. Switching off the
    // cabinet makes mic position irrelevant, even after a sample-rate change.
    Buffer low(1,2048);
    for (int i=0;i<2048;++i) low.setSample(0,i,.002f*std::sin(.02f*i));
    auto aSettings=defaults();
    aSettings[gateOn]=1;
    aSettings[threshold]=-30;
    a.reset(aSettings);
    auto quiet=low;
    a.process(quiet,aSettings);
    check(quiet.getMagnitude(0,2048)==0,"Gate closure");
    aSettings[gateOn]=0;
    aSettings[cabOn]=0;
    aSettings[mic]=0;
    auto bSettings=aSettings;
    bSettings[mic]=100;
    a.prepare(96000,131,aSettings);
    b.prepare(96000,131,bSettings);
    a.process(low,aSettings);
    check(low.getMagnitude(0,2048)>.001f,"Gate off");
    auto single=[]()
    {
        Buffer tone(1,1024);
        for (int i=0;i<1024;++i) tone.setSample(0,i,.1f*std::sin(.12f*i));
        return tone;
    };
    auto test=single(),copy=single();
    a.reset(aSettings);
    a.process(test,aSettings);
    b.process(copy,bSettings);
    for (int i=0;i<1024;++i) check(copy.getSample(0,i)==test.getSample(0,i),"Cab off");
    Engine reference;
    reference.prepare(96000,131,bSettings);
    auto expected=single();
    reference.process(expected,bSettings);
    a.reset(defaults());
    a.process(test,defaults());
    auto next=single(),other=single();
    b.process(next,bSettings);
    reference.process(other,bSettings);
    for (int i=0;i<1024;++i) check(next.getSample(0,i)==other.getSample(0,i),"Independent DSP");
    std::cout<<"Latency "<<delay<<", bypass, block splits, switching and crosstalk OK\n";
}

// Two independently picked synthetic takes for comparing transient response.
// Keep DI and reamps at their actual relative levels.
static Buffer phrase(int bpm)
{
    const int step=juce::roundToInt(sr*15./bpm);
    Buffer di(2,step*128+sr/2);
    di.clear();
    Random r(182);
    for (int c=0;c<2;++c)
    {
        auto pick=[&](int slot,int note,float steps,float volume,bool muted)
        {
            const int start=slot*step+r.nextInt(180);
            const int len=int(step*steps);
            const double f=440*std::pow(2.,(note-69)/12.)*(.997+.006*r.nextDouble());
            const double pos=.22+.18*r.nextDouble();
            for (int h=1;h<65 && h*f<9300;++h)
            {
                const double omega=MathConstants<double>::twoPi*h*f*std::sqrt(1+.000004*h*h)/sr;
                const double level=volume*std::sin(h*pos)*std::sin(h*.78)/std::pow(h,1.04);
                for (int i=0;i<len;++i)
                {
                    const double env=std::min({1.,i/21.,(len-i)/175.})*std::exp(-i*((muted?19.:2.)+h*.66)/sr);
                    di.addSample(c,start+i,float(env*level*std::sin(i*omega)));
                }
            }
            for (int i=0;i<480;++i)
                di.addSample(c,start+i,float((r.nextDouble()-.5)*volume*.21*std::exp(-i/119.)));
        };
        for (int i:{0,3,4,6,10,12,14,16,19,20,22,26,28})
            pick(i,i%8==6?37:36,i%4==0?1.6f:.76f,i%4==0?.23f:.145f,true);
        int riff[]{36,36,37,36,39,36,42,41,36,36,37,36,43,42,39,37};
        for (int i=0;i<32;++i) pick(32+i,riff[i%16],.94f,i%4?.155f:.21f,true);
        int run[]{36,39,42,43,47,49,54,55,61,67,70,67,61,55,54,49};
        for (int i=0;i<32;++i) pick(64+i,run[i%16],1.06f,.15f,false);
        pick(96,36,2,.23f,true);
        pick(99,36,.82f,.17f,true);
        pick(100,43,2,.2f,true);
        pick(104,79,19,.15f,false);
    }
    di.applyGain(.25f/di.getMagnitude(0,di.getNumSamples()));
    return di;
}
// The cabinet is linear with fixed controls. A static peak after the
// cabinet commutes with it. Fit its gain to the first 70 ms of the riff.
static void compare(const Buffer& base,const Buffer& punch,File file)
{
    Buffer band=base;
    const int n=base.getNumSamples();
    Tune t(160,.92f,sr);
    double xx=0,xy=0;
    for (int c=0;c<2;++c)
    {
        Filter filter;
        for (int i=0;i<n;++i)
        {
            float b=filter.run(base.getSample(c,i),t).band;
            band.setSample(c,i,b);
            if (i<sr*70/1000)
            {
                xx+=b*b;
                xy+=b*(punch.getSample(c,i)-base.getSample(c,i));
            }
        }
    }
    float amount=float(xy/xx);
    check(amount>0 && amount<.24f,"Static peak fit");
    Buffer fixed=base;
    for (int c=0;c<2;++c) fixed.addFrom(c,0,band,c,0,n,amount);
    auto rms=[n](const Buffer& b)
    {
        return std::hypot(b.getRMSLevel(0,0,n),b.getRMSLevel(1,0,n));
    };
    Buffer abc(2,3*n);
    int pos=0;
    for (const Buffer* take:std::array<const Buffer*,3>{&base,&punch,&fixed})
    {
        float scale=rms(base)/rms(*take);
        for (int c=0;c<2;++c) abc.copyFrom(c,pos,take->getReadPointer(c),n,scale);
        pos+=n;
    }
    check(abc.getMagnitude(0,3*n)<1,"ABC headroom");
    wav(file,abc);
    std::cout<<"Static comparison "<<Decibels::gainToDecibels(1+amount)<<" dB, "<<double(n)/sr<<" s each\n";
}
static void render(File out)
{
    for (int bpm:{120,210})
    {
        auto di=phrase(bpm);
        String suffix=String("-")+String(bpm)+".wav";
        wav(out.getChildFile("Synthetic-DI"+suffix),di);
        Engine e;
        auto s=defaults();
        e.prepare(sr,128,s);
        Buffer first;
        for (int mode:{0,1,2})
        {
            auto audio=di;
            s[impact]=mode==0?0.f:4.f;
            s[oversampling]=mode==2?1.f:0.f;
            e.reset(s);
            e.process(audio,s);
            float peak=audio.getMagnitude(0,audio.getNumSamples());
            float rms=audio.getRMSLevel(0,0,audio.getNumSamples());
            std::cout<<bpm<<" bpm, mode "<<mode<<" peak "<<peak<<" RMS "<<rms<<std::endl;
            check(peak<1 && rms>.02f,"Reamp level");
            if (mode==0) first.makeCopyOf(audio);
            if (mode==1)
            {
                compare(first,audio,out.getChildFile("Impact-ABC"+suffix));
                first.addFrom(0,0,audio,0,0,audio.getNumSamples(),-1.f);
                check(first.getMagnitude(0,0,audio.getNumSamples())>.01f,"Impact");
            }
            wav(out.getChildFile(String(mode==0?"Bare":mode==1?"Dissidence":"Dissidence-4x")+suffix),audio);
        }
    }
}
int main() try
{
    ScopedJuceInitialiser_GUI gui;
    auto out=File::getCurrentWorkingDirectory().getChildFile("build/effect_plugins/Dissidence/checks");
    check(out.createDirectory().wasOk(),"Output directory");
    checkState(out);
    checkAudio();
    render(out);
    return 0;
}
catch (const std::exception& e) { std::cerr<<e.what()<<std::endl; return 1; }
