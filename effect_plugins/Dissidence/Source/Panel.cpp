#include "Panel.h"

namespace diss
{
using namespace juce;
namespace
{
using R=Rectangle<float>;
const Colour white{0xffe9e4d6},steel{0xffaaa9a4},red{0xffff533b},black{0xff080808};
constexpr float pi=MathConstants<float>::pi;
constexpr int dialX(int i) { return 112+117*(i-gain); }

void label(Graphics& g,const String& text,R r,float size,Colour c,bool mono=false)
{
    g.setColour(c);
    g.setFont(Font(FontOptions(mono?"Consolas":"Segoe UI",size,Font::bold)));
    g.drawText(text,r,Justification::centred,false);
}
void disc(Graphics& g,float x,float y,float r,Colour c)
{
    g.setColour(c);
    g.fillEllipse(x-r,y-r,2*r,2*r);
}
void halo(Graphics& g,float x,float y,float r,Colour c)
{
    g.setGradientFill(ColourGradient(c,x,y,c.withAlpha(0.f),x+r,y,true));
    g.fillEllipse(x-r,y-r,2*r,2*r);
}
void metal(Graphics& g,float x,float y,float r,Colour a,Colour b)
{
    g.setGradientFill(ColourGradient(a,x-.4f*r,y-r,b,x+.4f*r,y+r,false));
    g.fillEllipse(x-r,y-r,2*r,2*r);
}
void screw(Graphics& g,float x,float y)
{
    disc(g,x,y+1,8,Colour(0xff363636));
    disc(g,x,y,8,black);
    metal(g,x,y,6,Colour(0xffbbbbad),Colour(0xff292622));
    g.setColour(black);
    g.drawLine(x-3,y+3,x+3,y-3,1.9f);
    g.drawLine(x+3,y+3,x-3,y-3,1.9f);
}

void badge(Graphics& g)
{
    // Cut-steel lettering on a black backing. Extrude below the face.
    GlyphArrangement glyphs;
    glyphs.addLineOfText(Font(FontOptions("Arial Black",100.f,Font::plain)).withExtraKerningFactor(.025f),
                         "DISSIDENCE",0,0);
    Path mark;
    glyphs.createPath(mark);
    mark.applyTransform(mark.getTransformToScaleToFit(316,153,528,78,false));
    mark.applyTransform(AffineTransform(1,-.14f,27,0,1,0));
    g.setColour(black);
    g.strokePath(mark,PathStrokeType(11),AffineTransform::translation(2,6));
    for (int i=6;i>0;--i)
    {
        g.setColour(Colour(0xff34312e));
        g.fillPath(mark,AffineTransform::translation(0,float(i)));
    }
    ColourGradient silver(Colour(0xfff8f4df),0,154,Colour(0xffb9b3a6),0,231,false);
    silver.addColour(.44,Colour(0xffe5e1d7));
    silver.addColour(.5,Colour(0xff97948b));
    silver.addColour(.88,Colour(0xffe4e0d3));
    g.setGradientFill(silver);
    g.fillPath(mark);
    g.setColour(white);
    g.strokePath(mark,PathStrokeType(1.2f));
    for (int i=0;i<3;++i)
    {
        float x=558.f+i*18;
        g.setColour(red);
        g.drawLine(x+8,257,x,270,9);
    }
    for (float x:{382.f,617.f})
    {
        g.setColour(Colour(0xffaf3529));
        g.fillRect(x,262.f,161.f,2.f);
    }
}

Image chassis()
{
    Image im(Image::RGB,Panel::width,Panel::height,true);
    Graphics g(im);
    g.fillAll(Colour(0xff151618));
    g.setColour(black);
    g.fillRoundedRectangle(0,56,1160,499,16);
    g.setColour(Colour(0xff262525));
    g.fillRoundedRectangle(3,58,1154,493,14);
    Random random(3935);
    for (int i=0;i<57000;++i)
    {
        int x=random.nextInt(1150)+5,y=61+random.nextInt(486);
        if (x>40 && x<1120 && y>90 && y<522) continue;
        g.setColour(Colours::black.withAlpha(random.nextFloat()*.54f));
        g.fillRect(x,y,2,2);
        g.setColour(Colours::white.withAlpha(.055f));
        g.fillRect(x,y,2,1);
    }
    g.setColour(Colour(0xff494745));
    g.drawRoundedRectangle(3,58,1154,493,14,1.5f);
    for (float x:{24.f,1136.f})
        for (float y:{78.f,530.f}) screw(g,x,y);

    g.setColour(Colour(0xff67625a));
    g.fillRoundedRectangle(38,89,1084,433,9);
    g.setColour(black);
    g.fillRoundedRectangle(39,88,1082,432,9);
    g.setGradientFill(ColourGradient(Colour(0xff393939),0,95,Colour(0xff1c1c1f),0,310,false));
    g.fillRoundedRectangle(46,95,1068,219,5);
    // Staggered perforations, with a muted red reflection behind the mesh.
    for (int row=0;row<20;++row)
        for (int col=0;col<88;++col)
        {
            float x=54.f+12*col+6*(row%2),y=102.f+10.6f*row;
            float edge=std::abs(x-580)/530;
            float light=std::max(0.f,1-std::abs(y-211)/110)*edge;
            disc(g,x,y+.9f,4.9f,Colour(0xff525151));
            disc(g,x,y,4.9f,black);
            disc(g,x,y+.6f,3.9f,Colour(0xff09090a).interpolatedWith(Colour(0xffa91e0e),light*light));
        }
    for (float x:{75.f,1085.f})
        for (float y:{121.f,285.f}) screw(g,x,y);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(.88f),0,95,Colours::transparentBlack,0,148,false));
    g.fillRect(46,95,1068,54);
    badge(g);
    g.setGradientFill(ColourGradient(Colour(0xff353538),0,318,Colour(0xff151516),0,512,false));
    g.fillRect(46,318,1068,194);
    for (int i=0;i<1200;++i)
    {
        g.setColour((i%2?Colours::black:Colours::white).withAlpha(.028f));
        g.fillRect(48+random.nextInt(847),319+random.nextInt(192),random.nextInt(216),1);
    }
    g.setColour(Colour(0xff87837c));
    g.fillRect(46,318,1068,1);
    g.setColour(Colour(0xff76281e));
    g.fillRect(46,320,1068,2);
    g.setColour(Colour(0xff555457));
    g.fillRect(992,340,1,150);
    label(g,"POWER",{1004,330,98,24},16,white);
    label(g,"MD   /   01",{1003,470,100,28},13,steel,true);
    label(g,"M E L A N C H O L Y    D O L P H I N",{380,519,400,31},13,steel);
    for (float x:{280.f,626.f,831.f})
    {
        g.setColour(Colour(0xff363638));
        g.fillRect(x,15.f,1.f,26.f);
    }
    return im;
}

void ray(Graphics& g,float x,float y,float a,float r,float end,float width)
{
    float dx=std::sin(a),dy=-std::cos(a);
    g.drawLine(x+r*dx,y+r*dy,x+end*dx,y+end*dy,width);
}

String display(int i,float v)
{
    if (std::abs(v)<.001f) v=0;
    const String unit=defs[i].unit;
    return (v>0 && unit=="dB"?String("+"):String())+String(v,defs[i].step==1?0:1)
        +(unit.isEmpty()?String():" "+unit);
}

struct DialStyle final : LookAndFeel_V4
{
    void drawRotarySlider(Graphics& g,int,int,int w,int h,float t,float,float,Slider& slider) override
    {
        const int id=slider.getComponentID().getIntValue();
        const bool active=slider.isMouseOverOrDragging();
        const bool main=id>=gain && id<=master;
        const bool accent=id==impact;
        const float x=w*.5f,y=80;
        const auto value=display(id,(float)slider.getValue());
        if (!main)
        {
            R box(0,0,float(w),float(h));
            g.setColour(black);
            g.fillRoundedRectangle(box,4);
            g.setColour(active?red:Colour(0xff434447));
            g.drawRoundedRectangle(box.reduced(.6f),4,1);
            label(g,value,box,16,active?red:white,true);
            g.setColour(Colour(0xffb84434));
            g.fillRect(3.f,float(h-3),t*(w-6),2.f);
            return;
        }
        const String names[]{"GAIN","GRIP","BASS","MID","FREQ","TREBLE","IMPACT","MASTER"};
        label(g,names[id-gain],{0,0,float(w),24},17,accent?red:white);
        const float arc=.76f*pi;
        const float angle=(2*t-1)*arc;
        halo(g,x,y+5,48,Colours::black);
        for (int k=0;k<=40;++k)
        {
            bool major=k%4==0;
            g.setColour(k<=40*t+.01f?(accent?red:white):Colour(0xff777574));
            ray(g,x,y,(k*.05f-1)*arc,41,major?48:44,major?2.f:1.f);
        }
        if (accent)
        {
            Path p;
            p.addCentredArc(x,y,39,39,0,-arc,arc,true);
            g.setColour(Colour(0xffd53323));
            g.strokePath(p,PathStrokeType(2));
        }
        disc(g,x+1,y+4,37,black);
        metal(g,x,y,36,Colour(0xff777572),black);
        disc(g,x,y,34,Colour(0xff151515));
        for (int i=0;i<52;++i)
        {
            float a=2*pi*i/52+angle;
            g.setColour(Colour(0xff49494a));
            ray(g,x,y,a,28,34,1.45f);
            g.setColour(black);
            ray(g,x,y,a+.05f,28,34,2);
        }
        metal(g,x,y,29,Colour(0xffaaa79e),Colour(0xff222222));
        metal(g,x,y,27,Colour(0xff515052),Colour(0xff101011));
        for (int r=6;r<27;r+=2)
        {
            g.setColour(Colours::black.withAlpha(.13f));
            g.drawEllipse(x-r,y-r,2.f*r,2.f*r,.8f);
        }
        g.setColour(black);
        ray(g,x,y,angle,6,34,6);
        g.setColour(accent?red:Colours::ivory);
        ray(g,x,y,angle,7,34,3.8f);
        label(g,value,{0,139,float(w),29},17,active||accent?red:white,true);
    }
};
struct Key final : TextButton
{
    bool rocker=false;
    void paintButton(Graphics& g,bool over,bool pressed) override
    {
        bool on=getToggleState();
        if (rocker)
        {
            metal(g,38,14,9,steel,black);
            disc(g,38,14,7,Colour(0xff431915));
            if (on)
            {
                halo(g,38,14,20,red.withAlpha(.42f));
                disc(g,38,14,6,red);
                disc(g,36,12,2,white);
            }
            g.setColour(black);
            g.fillRoundedRectangle(14,34,48,63,5);
            g.setGradientFill(ColourGradient(on?Colour(0xfffa5037):Colour(0xff370908),0,37,
                                             on?Colour(0xff740c07):Colour(0xff963025),0,93,false));
            g.fillRoundedRectangle(18,38,40,55,3);
            g.setColour(over?white:Colour(0xffb06453));
            g.drawRoundedRectangle(18,38,40,55,3,1);
            label(g,"I",{18,40,40,23},18,white);
            label(g,"O",{18,66,40,23},17,white);
            return;
        }
        R r=getLocalBounds().toFloat().reduced(1);
        g.setColour(pressed?Colour(0xff383838):black);
        g.fillRoundedRectangle(r,4);
        g.setColour(over?white:on?red:Colour(0xff434447));
        g.drawRoundedRectangle(r,4,1);
        if (getClickingTogglesState())
        {
            disc(g,15,r.getCentreY(),4,on?red:Colour(0xff4a4949));
            r.removeFromLeft(14);
        }
        label(g,getButtonText(),r,15,on?red:white);
    }
};
}

struct Panel::Surface final : Component, private Timer
{
    State& state;
    Meters& meters;
    Image art=chassis();
    DialStyle style;
    std::array<Slider,count> knobs;
    Key powerKey,gateKey,cabKey,quality,previous,patch,next;
    std::array<std::unique_ptr<State::SliderAttachment>,count> sliders;
    std::array<std::unique_ptr<State::ButtonAttachment>,count> buttons;
    float input=0,output=0;
    int selected=0;

    Surface(State& s,Meters& m) : state(s),meters(m)
    {
        setSize(Panel::width,Panel::height);
        setOpaque(true);
        for (int i=0;i<count;++i)
        {
            if (defs[i].kind!=Kind::number) continue;
            auto& k=knobs[i];
            addAndMakeVisible(k);
            k.setName(defs[i].name);
            k.setComponentID(String(i));
            k.setLookAndFeel(&style);
            k.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            k.setMouseDragSensitivity(180);
            k.setDoubleClickReturnValue(true,defs[i].initial);
            k.setMouseCursor(MouseCursor::UpDownResizeCursor);
            k.setTooltip(defs[i].description);
            sliders[i]=std::make_unique<State::SliderAttachment>(state,defs[i].id,k);
            if (i>=gain && i<=master) k.setBounds(dialX(i)-56,329,112,172);
        }
        knobs[inputTrim].setBounds(78,12,85,32);
        knobs[outputTrim].setBounds(966,12,87,32);
        knobs[threshold].setBounds(245,571,96,32);
        knobs[releaseMs].setBounds(434,571,92,32);
        knobs[mic].setBounds(1042,571,90,32);

        auto key=[&](Key& k,String title,int x,int y,int w,int h,int id=-1)
        {
            addAndMakeVisible(k);
            k.setButtonText(title);
            k.setName(id<0?title:String(defs[id].name));
            k.setBounds(x,y,w,h);
            k.setMouseCursor(MouseCursor::PointingHandCursor);
            if (id<0) return;
            k.setClickingTogglesState(true);
            k.setTooltip(defs[id].description);
            buttons[id]=std::make_unique<State::ButtonAttachment>(state,defs[id].id,k);
        };
        powerKey.rocker=true;
        key(powerKey,"POWER",1015,355,76,105,power);
        key(gateKey,"GATE",26,569,98,36,gateOn);
        key(cabKey,"CAB",650,569,91,36,cabOn);
        key(quality,"OS  OFF",678,10,108,36,oversampling);
        key(previous,"<",305,10,36,36);
        key(patch,"PRESET",346,10,211,36);
        key(next,">",562,10,36,36);
        previous.onClick=[this]{ apply((selected+int(std::size(presets))-1)%std::size(presets)); };
        next.onClick=[this]{ apply((selected+1)%std::size(presets)); };
        patch.onClick=[this]
        {
            PopupMenu menu;
            for (int i=0;i<int(std::size(presets));++i)
                menu.addItem(i+1,title(i),true,matches(i));
            menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&patch).withMinimumWidth(patch.getWidth()),
                [safe=SafePointer<Surface>(this)](int result)
                {
                    if (safe && result>0) safe->apply(result-1);
                });
        };
        timerCallback();
        startTimerHz(25);
    }
    ~Surface() override
    {
        stopTimer();
        for (auto& k:knobs) k.setLookAndFeel(nullptr);
    }
    String title(int index) const
    {
        return "0"+String(index+1)+"    "+String(presets[index].name).toUpperCase();
    }
    bool matches(int index) const
    {
        const auto& p=presets[index];
        for (int i=gain;i<=master;++i)
            if (std::abs(knobs[i].getValue()-p.knobs[i-gain])>.01) return false;
        return std::abs(knobs[mic].getValue()-p.position)<.01;
    }
    void apply(int index)
    {
        const auto& p=presets[index];
        auto set=[this](int i,float v)
        {
            auto* param=state.getParameter(defs[i].id);
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(v));
            param->endChangeGesture();
        };
        selected=index;
        for (int i=gain;i<=master;++i) set(i,p.knobs[i-gain]);
        set(mic,p.position);
    }
    void timerCallback() override
    {
        String name="CUSTOM";
        for (int i=0;i<int(std::size(presets));++i)
            if (matches(i)) { selected=i; name=title(i); break; }
        patch.setButtonText(name);
        quality.setButtonText(quality.getToggleState()?"OS   4x":"OS   OFF");
        input=std::max(meters.input.exchange(0),input*.86f);
        output=std::max(meters.output.exchange(0),output*.86f);
        repaint(170,16,100,24);
        repaint(856,16,100,24);
    }
    void paint(Graphics& g) override
    {
        g.drawImageAt(art,0,0);
        label(g,"INPUT",{13,9,60,37},14,steel);
        label(g,"OUTPUT",{1056,9,86,37},14,steel);
        auto meter=[&](int x,float level)
        {
            float n=18+Decibels::gainToDecibels(level)/2.4f;
            for (int k=0;k<18;++k)
            {
                g.setColour(k+1<=n?(k>=17?red:k>=14?Colour(0xffe6a54e):white):Colour(0xff3d3d3d));
                g.fillRect(x+5*k,21,3,14);
            }
        };
        meter(175,input);
        meter(861,output);
        label(g,"THRESHOLD",{129,569,112,36},14,steel);
        label(g,"RELEASE",{350,569,80,36},14,steel);
        label(g,"BRITISH   4 x 12",{752,569,155,36},15,white,true);
        label(g,"MIC POSITION",{918,569,116,36},14,steel);
        g.setColour(Colour(0xff454547));
        g.fillRect(580,573,1,28);
    }
};

Panel::Panel(State& s,Meters& m) : surface(std::make_unique<Surface>(s,m))
{
    addAndMakeVisible(*surface);
}
Panel::~Panel()=default;
void Panel::resized()
{
    surface->setTransform(AffineTransform::scale(getWidth()/float(width),getHeight()/float(height)));
}
}
