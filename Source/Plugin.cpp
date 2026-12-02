#include "Processor.h"

namespace np {
namespace {
struct Palette
{
    Colour background, panel, border, ink, dim, accent, active, knob;
};
const Palette nightShot { Colour(0xff050805), Colour(0xff0c160e), Colour(0xff2c4a31),
    Colour(0xffddf7de), Colour(0xffa1bf9e), Colour(0xff87f67d), Colour(0xff204825), Colour(0xff17281a) };
const Palette xRay { Colour(0xff070e18), Colour(0xff101e31), Colour(0xff354f6a),
    Colour(0xffedf7ff), Colour(0xffa6bfd6), Colour(0xff9fdcff), Colour(0xff234b69), Colour(0xff1b3249) };
const Palette blood { Colour(0xff0a0405), Colour(0xff1d090d), Colour(0xff52202a),
    Colour(0xffffeeef), Colour(0xffd6a0a6), Colour(0xffff4c61), Colour(0xff6c1a2a), Colour(0xff321019) };
const Identifier modulationMarker {"liveModulation"};
class Theme final : public LookAndFeel_V4
{
public:
    Theme() { apply(ThemeId::nightShot); }
    ThemeId id() const { return currentId; }
    const Palette& palette() const { return *activePalette; }
    void apply(ThemeId newId)
    {
        currentId = newId;
        activePalette = newId == ThemeId::blood ? &blood : newId == ThemeId::xRay ? &xRay : &nightShot;
        const auto& [background,panel,border,ink,dim,accent,active,knob] = palette();
        setColour(Label::textColourId,ink);
        setColour(TooltipWindow::backgroundColourId,panel);
        setColour(TooltipWindow::textColourId,ink);
        setColour(TooltipWindow::outlineColourId,border);
        setColour(ComboBox::arrowColourId,accent);
        setColour(PopupMenu::highlightedTextColourId,ink);
        setColour(ComboBox::backgroundColourId,panel);
        setColour(ComboBox::outlineColourId,border);
        setColour(ComboBox::textColourId,ink);
        setColour(TextButton::buttonColourId,panel);
        setColour(TextButton::buttonOnColourId,active);
        setColour(TextButton::textColourOffId,ink);
        setColour(TextButton::textColourOnId,ink);
        setColour(Slider::trackColourId,accent);
        setColour(Slider::thumbColourId,accent);
        setColour(Slider::textBoxTextColourId,ink);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(PopupMenu::backgroundColourId,panel);
        setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,active);
    }
    void drawButtonText(Graphics& g,TextButton& button,bool,bool) override
    {
        g.setColour(palette().ink.withMultipliedAlpha(button.isEnabled() ? 1.f : .5f));
        g.setFont(Font(FontOptions(13.f)));
        g.drawFittedText(button.getButtonText(),button.getLocalBounds().reduced(3,0),Justification::centred,1);
    }
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float position,float first,float last,Slider& slider) override
    {
        const float r = .44f*float(jmin(w,h));
        const Point<float> centre(float(x)+float(w)*.5f,float(y)+float(h)*.5f);
        const auto c = centre;
        const auto bounds = Rectangle<float>(r*2,r*2).withCentre(c);
        g.setColour(palette().knob); g.fillEllipse(bounds.reduced(r*.18f));
        Path rail, progress;
        rail.addCentredArc(c.x,c.y,r,r,0,first,last,true);
        const float angle=lerp(first,last,position);
        progress.addCentredArc(c.x,c.y,r,r,0,first,angle,true);
        g.setColour(palette().border); g.strokePath(rail,PathStrokeType(3));
        g.setColour(palette().accent); g.strokePath(progress,PathStrokeType(3));
        g.drawLine(Line<float>(c+Point<float>(std::sin(angle),-std::cos(angle))*(r*.47f),
                               c+Point<float>(std::sin(angle),-std::cos(angle))*(r*.76f)),2.5f);
        const auto marker=slider.getProperties().getWithDefault(modulationMarker,-1.f);
        const float modulated=float(marker);
        if (modulated>=0.f && slider.isEnabled())
        {
            const float theta=lerp(first,last,modulated);
            const auto point=c+Point<float>(std::sin(theta),-std::cos(theta))*r;
            g.setColour(palette().ink);
            g.fillEllipse(Rectangle<float>(7.f,7.f).withCentre(point));
            g.setColour(palette().accent);
            g.drawEllipse(Rectangle<float>(7.f,7.f).withCentre(point),1.f);
        }
    }

    void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float sliderPos,float minPos,float maxPos,
                          Slider::SliderStyle style,Slider& slider) override
    {
        LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,sliderPos,minPos,maxPos,style,slider);
        const float marker=float(slider.getProperties().getWithDefault(modulationMarker,-1.f));
        if (style!=Slider::LinearHorizontal || marker<0.f || !slider.isEnabled()) return;
        const float centre=float(y)+float(h)*.5f;
        const float position=float(x)+marker*float(w);
        g.setColour(palette().accent.withAlpha(.55f));
        g.drawLine(sliderPos,centre+5.f,position,centre+5.f,2.f);
        const auto dot=Rectangle<float>(8.f,8.f).withCentre({position,centre+5.f});
        g.setColour(palette().ink);
        g.fillEllipse(dot);
        g.setColour(palette().accent);
        g.drawEllipse(dot,1.4f);

    }
private:
    ThemeId currentId = ThemeId::nightShot;
    const Palette* activePalette = &nightShot;
};

constexpr bool compactKnob(P id) { return id==mix || id==output || id==glide || id==tune; }
constexpr bool rotaryControl(P id) { return (id>=knock && id<=length) || compactKnob(id); }

// Descriptions are indexed by the same parameter IDs as the controls.
constexpr const char* parameterTips[] {
    "Selects the sound engine used to generate the bass.",
    "Adds punch and emphasis to the start of each note.",
    "Sets how much dedicated sub bass is added to the sound.",
    "Adds distortion. Choose its character with Drive Mode.",
    "Shapes brightness by changing the filter cutoff and engine voicing.",
    "Scales how long notes decay and ring out after release.",
    "Sets the time for pitch to slide between notes, in milliseconds.",
    "Transposes the sound by up to 48 semitones. Double-click to reset to 0.",
    "Chooses single-note, legato, or polyphonic playing.",
    "Blends the dry synth signal with the effects.",
    "Adjusts the final output level in decibels.",
    "Selects the primary oscillator waveform.",
    "Selects the second oscillator waveform.",
    "Blends the second oscillator into the analog sound.",
    "Offsets the second oscillator's pitch in cents.",
    "Changes the duty cycle of the pulse waveform.",
    "Sets the starting phase for Osc A and the main voice.",
    "Sets the initial downward pitch sweep on 808, FM, and Hybrid sounds.",
    "Sets how quickly the initial pitch sweep settles.",
    "Adds a short noise burst to the attack of the 808 voice.",
    "Sets the level of the sine-wave sub oscillator.",
    "Places the sub oscillator at the played octave or below it.",
    "Sets how quickly a new note rises to full level.",
    "Sets how quickly the level falls from the attack peak to sustain.",
    "Sets the level held after decay while a note is active.",
    "Sets how long a note fades after key release.",
    "Sets the filter cutoff frequency in hertz.",
    "Emphasizes frequencies near the filter cutoff.",
    "Selects the filter response or bypasses the filter.",
    "Sets how far the attack envelope moves the filter cutoff.",
    "Sets how strongly the filter cutoff follows incoming note pitch.",
    "Moves through wavetable frames or the built-in waveform blend.",
    "Bends the wavetable phase to change its harmonic character.",
    "Sets the main FM modulator's frequency relative to the carrier.",
    "Sets the strength of FM modulation and the resulting harmonics.",
    "Sets how quickly the FM attack modulation fades.",
    "Changes how the FM operators are connected.",
    "Feeds the FM modulator back into itself for a rougher tone.",
    "Sets operator 3's frequency relative to the carrier.",
    "Sets operator 4's frequency relative to the carrier.",
    "Sets the 808 layer level in the Hybrid engine.",
    "Sets the analog layer level in the Hybrid engine.",
    "Sets the wavetable layer level in the Hybrid engine.",
    "Sets the FM layer level in the Hybrid engine.",
    "Sets the modulation cycle speed in hertz.",
    "Sets how strongly the LFO moves its selected target.",
    "Selects the parameter the LFO modulates.",
    "Selects the shape of the modulation cycle.",
    "Selects the distortion curve used by Drive.",
    "Reduces audio resolution for a grainier sound.",
    "Controls peak compression. Higher values tighten the dynamics.",
    "Lowers the clipping threshold for harder peaks.",
    "Keeps the dedicated sub oscillator outside the wet effects path.",
    "Caps the final output peaks.",
    "Adjusts pitch by up to one semitone in cents.",
    "Sets the pitch-wheel range in semitones.",
    "Sets how strongly MIDI velocity affects note volume.",
    "Chooses a held sustain level or a one-shot decay to silence.",
    "Blends in a modulated copy for a thicker stereo sound.",
    "Adds a short sweeping delay for a comb-filter effect.",
    "Adds a room tail after each note.",
    "Adds short stereo echoes.",
    "Selects a plucked electric or acoustic bass voice for the analog layer.",
    "Offsets Osc A pitch in cents.",
    "Sets the duty cycle of the pulse waveform on Osc B.",
    "Sets the point in the waveform where Osc B starts.",
    "Selects a built-in wavetable or the last imported wavetable WAV.",
    "Changes the shape of the initial pitch drop.",
    "Balances the dedicated sub across notes. Zero leaves its original level.",
    "Centers the low-frequency stereo content. Zero turns it off.",
    "Fingered glides on overlapping notes. Always can glide after a gap.",
    "Fixed Time takes the same time for every interval. Fixed Rate uses the Glide time per octave."

};
static_assert(std::size(parameterTips)==count);

class NavigationSlider final : public Slider
{
public:
    std::function<void()> onNavigate;

    void mouseDown(const MouseEvent& event) override
    {
        navigating=event.mods.isPopupMenu() && bool(onNavigate);
        if (!navigating) Slider::mouseDown(event);
    }
    void mouseDrag(const MouseEvent& event) override
    {
        if (!navigating) Slider::mouseDrag(event);
    }
    void mouseUp(const MouseEvent& event) override
    {
        if (navigating)
        {
            navigating=false;
            if (event.mouseWasClicked() && onNavigate) onNavigate();
        }
        else Slider::mouseUp(event);
    }
private:
    bool navigating=false;
};

int draggedLfoRoute(const var& description)
{
    const auto tag=description.toString();
    if (!tag.startsWith("np-lfo:")) return -1;
    const int route=tag.fromFirstOccurrenceOf(":",false,false).getIntValue()-1;
    return isPositiveAndBelow(route,lfoRouteCount) ? route : -1;
}

class Control final : public Component, public SettableTooltipClient, public DragAndDropTarget
{
public:
    Control(Processor& proc,P id,std::function<void()> navigate) : processor(proc), parameter(id), raw(*proc.state.getRawParameterValue(specs[id].id))
    {
        const auto& spec = specs[id];
        const bool compact = compactKnob(id);
        const bool rotary = rotaryControl(id);
        label.setText(spec.label,dontSendNotification);
        if (rotary) slider.onNavigate=std::move(navigate);
        slider.setTooltip(parameterTips[id]);
        label.setJustificationType(rotary ? Justification::centred : Justification::centredLeft);
        label.setFont(Font(FontOptions(rotary && !compact ? 15.f : 12.f).withStyle("Bold")));
        addAndMakeVisible(label);
        if (spec.choices)
        {
            choice.addItemList(StringArray::fromTokens(spec.choices,"|",""),1);
            addAndMakeVisible(choice);
            comboLink=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,spec.id,choice);
        }
        else
        {
            slider.setSliderStyle(rotary ? Slider::RotaryHorizontalVerticalDrag : Slider::LinearHorizontal);
            slider.setTextBoxStyle(rotary ? Slider::TextBoxBelow : Slider::TextBoxRight,false,rotary && !compact ? 58 : 46,compact ? 15 : 19);
            addAndMakeVisible(slider);
            sliderLink=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.state,spec.id,slider);
            if (id==tune) slider.setDoubleClickReturnValue(true,0);
        }
        refreshTooltip(true);
    }
    bool isInterestedInDragSource(const SourceDetails& source) override
    {
        return slider.isVisible() && slider.isEnabled() && draggedLfoRoute(source.description)>=0
            && std::find(lfoTargets.begin(),lfoTargets.end(),parameter)!=lfoTargets.end();
    }
    void itemDragEnter(const SourceDetails&) override { dropHighlight=true; repaint(); }
    void itemDragExit(const SourceDetails&) override { dropHighlight=false; repaint(); }
    void itemDropped(const SourceDetails& source) override
    {
        dropHighlight=false;
        repaint();
        if (!isInterestedInDragSource(source)) return;
        const int route=draggedLfoRoute(source.description);
        const auto destination=std::find(lfoTargets.begin(),lfoTargets.end(),parameter);
        auto* target=processor.state.getParameter(lfoParameterId(route,"Target"));
        auto* depth=processor.state.getParameter(lfoParameterId(route,"Depth"));
        processor.undo.beginNewTransaction("Assign LFO target");
        if (target!=nullptr)
        {
            const bool newlyAssigned=target->getValue()==0.f;
            target->beginChangeGesture();
            target->setValueNotifyingHost(target->convertTo0to1(float(1+(destination-lfoTargets.begin()))));
            target->endChangeGesture();
            if (newlyAssigned && depth!=nullptr && depth->getValue()==0.f)
            {
                depth->beginChangeGesture();
                depth->setValueNotifyingHost(depth->convertTo0to1(25.f));
                depth->endChangeGesture();
            }
        }
    }
    void paintOverChildren(Graphics& g) override
    {
        if (!dropHighlight) return;
        g.setColour(findColour(Slider::thumbColourId));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.f),4.f,1.5f);
    }
    void showModulation(float value)
    {
        const float position=std::isfinite(value)
            ? float(slider.valueToProportionOfLength(jlimit(slider.getMinimum(),slider.getMaximum(),double(value))))
            : -1.f;
        if (slider.getProperties().set(modulationMarker,var(position))) slider.repaint();
    }
    void setApplicable(bool applies)
    {
        if (slider.isEnabled()!=applies || choice.isEnabled()!=applies)
        {
            slider.setEnabled(applies);
            choice.setEnabled(applies);
            setAlpha(applies ? 1.f : .43f);
        }
        refreshTooltip(applies);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds(r.removeFromTop(19));
        slider.setBounds(r);
        choice.setBounds(r.removeFromTop(28));
    }
private:
    void refreshTooltip(bool applies)
    {
        String tip=parameterTips[parameter];
        if (parameter==engine)
        {
            constexpr const char* engines[] {
                "808: A sine or triangle bass with a punchy pitch envelope.",
                "Analog: Two oscillators or a modeled plucked bass.",
                "Wavetable: A morphing waveform or an imported wavetable.",
                "FM: Frequency modulation for metallic and percussive tones.",
                "Hybrid: Blends 808, analog, wavetable, and FM layers."
            };
            if (isPositiveAndBelow(int(raw.load(std::memory_order_relaxed)),int(std::size(engines))))
                tip=engines[int(raw.load(std::memory_order_relaxed))];
        }
        else if (parameter==mode)
        {
            constexpr const char* voices[] {
                "Mono: Plays one note at a time and retriggers its envelope.",
                "Legato: Overlapping notes carry the envelope forward.",
                "Poly: Plays overlapping notes with separate envelopes."
            };
            if (isPositiveAndBelow(int(raw.load(std::memory_order_relaxed)),int(std::size(voices))))
                tip=voices[int(raw.load(std::memory_order_relaxed))];
        }
        if (parameter==chorus || parameter==flanger)
            tip+=" The moving dot shows the effect's delay sweep.";
        else if (std::find(lfoTargets.begin(),lfoTargets.end(),parameter)!=lfoTargets.end())
            tip+=" The moving dot shows live LFO modulation.";
        if (!applies) tip+=" Unavailable for the current engine or sound source.";
        else if (rotaryControl(parameter)) tip+=" Right-click to open the related Advanced section.";
        if (tip==getTooltip()) return;
        setTooltip(tip);
        label.setTooltip(tip);
        choice.setTooltip(tip);
        slider.setTooltip(tip);
        for (auto* child:slider.getChildren())
            if (auto* value=dynamic_cast<Label*>(child)) value->setTooltip(tip);
    }

    Processor& processor;
    bool dropHighlight=false;
    const P parameter;
    const std::atomic<float>& raw;
    Label label;
    ComboBox choice;
    NavigationSlider slider;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> comboLink;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> sliderLink;
};

class LfoDragHandle final : public TextButton
{
public:
    explicit LfoDragHandle(int index) : route(index)
    {
        setTooltip("Drag onto a knob or slider. Drag again to change the target.");
        setMouseCursor(MouseCursor::DraggingHandCursor);
        setViewportIgnoreDragFlag(true);
    }
    void mouseDrag(const MouseEvent& event) override
    {
        if (!event.mouseWasDraggedSinceMouseDown()) return;
        if (auto* drag=DragAndDropContainer::findParentDragContainerFor(this);
            drag!=nullptr && !drag->isDragAndDropActive())
            drag->startDragging("np-lfo:"+String(route+1),this);
    }
private:
    int route;
};

class LfoRouteEditor final : public Component
{
public:
    LfoRouteEditor(AudioProcessorValueTreeState& state,int route)
        : target(state.getRawParameterValue(lfoParameterId(route,"Target"))),handle(route)
    {
        number.setText(String(route+1),dontSendNotification);
        number.setJustificationType(Justification::centred);
        shapeMenu.addItemList({"Sine","Triangle","Saw","Square"},1);
        syncMenu.addItemList(lfoSyncNames(),1);
        syncMenu.setTooltip("Use Hz or select a beat division synced to the DAW tempo.");
        directionMenu.addItemList({"Bipolar","Positive","Negative"},1);
        directionMenu.setTooltip("Bipolar moves around the base value. Positive moves above it, and Negative moves below it.");
        directionMenu.setTitle("LFO "+String(route+1)+" direction");
        shapeMenu.setTooltip("Choose the shape of this route's sweep.");
        rate.setTooltip("Set the speed of this route in hertz.");
        depth.setTooltip("Set how far this route moves its target. Zero turns it off.");
        for (auto* slider:{&rate,&depth})
        {
            slider->setSliderStyle(Slider::LinearHorizontal);
            slider->setTextBoxStyle(Slider::TextBoxRight,false,48,20);
        }
        for (auto* item:{static_cast<Component*>(&number),static_cast<Component*>(&handle),
                        static_cast<Component*>(&rate),static_cast<Component*>(&depth),static_cast<Component*>(&shapeMenu),
                        static_cast<Component*>(&directionMenu),static_cast<Component*>(&syncMenu)})
            addAndMakeVisible(*item);
        handle.setTitle("Drag LFO "+String(route+1)+" onto a control");
        rate.setTitle("LFO "+String(route+1)+" rate");
        depth.setTitle("LFO "+String(route+1)+" depth");
        shapeMenu.setTitle("LFO "+String(route+1)+" shape");
        rateLink=std::make_unique<SliderAttachment>(state,lfoParameterId(route,"Rate"),rate);
        depthLink=std::make_unique<SliderAttachment>(state,lfoParameterId(route,"Depth"),depth);
        shapeLink=std::make_unique<ComboAttachment>(state,lfoParameterId(route,"Shape"),shapeMenu);
        directionLink=std::make_unique<ComboAttachment>(state,lfoParameterId(route,"Polarity"),directionMenu);
        syncLink=std::make_unique<ComboAttachment>(state,lfoParameterId(route,"Sync"),syncMenu);
        syncMenu.onChange=[this]{rate.setEnabled(syncMenu.getSelectedItemIndex()==0);};
        rate.setEnabled(syncMenu.getSelectedItemIndex()==0);
    }
    bool refreshTarget()
    {
        const int selection=int(target->load(std::memory_order_relaxed))-1;
        const bool normal=isPositiveAndBelow(selection,int(lfoTargets.size()));
        const int legacy=selection-int(lfoTargets.size());
        const bool noteSynced=isPositiveAndBelow(legacy,int(legacyLfoTargets.size()));
        const bool assigned=normal || noteSynced;
        const String text=normal ? specs[lfoTargets[size_t(selection)]].label
            : noteSynced ? legacyLfoTargets[size_t(legacy)] : "Drag to a control";
        if (handle.getButtonText()!=text) handle.setButtonText(text);
        handle.setToggleState(assigned,dontSendNotification);
        return assigned;
    }
    static std::array<Rectangle<int>,7> columns(Rectangle<int> area)
    {
        std::array<Rectangle<int>,7> result;
        result[0]=area.removeFromLeft(35);
        const int width=area.getWidth();
        result[1]=area.removeFromLeft(width*23/100).reduced(3,0);
        result[2]=area.removeFromLeft(width*16/100).reduced(3,0);
        result[3]=area.removeFromLeft(width*16/100).reduced(3,0);
        result[4]=area.removeFromLeft(width*16/100).reduced(3,0);
        result[5]=area.removeFromLeft(width*16/100).reduced(3,0);
        result[6]=area.reduced(3,0);
        return result;
    }
    void resized() override
    {
        const auto bounds=columns(getLocalBounds().reduced(0,3));
        number.setBounds(bounds[0]);
        handle.setBounds(bounds[1]);
        rate.setBounds(bounds[2]);
        depth.setBounds(bounds[3]);
        shapeMenu.setBounds(bounds[4]);
        directionMenu.setBounds(bounds[5]);
        syncMenu.setBounds(bounds[6]);
    }
private:
    using ComboAttachment=AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment=AudioProcessorValueTreeState::SliderAttachment;
    Label number;
    std::atomic<float>* target;
    LfoDragHandle handle;
    ComboBox shapeMenu,directionMenu,syncMenu;
    Slider rate,depth;
    std::unique_ptr<ComboAttachment> shapeLink,directionLink,syncLink;
    std::unique_ptr<SliderAttachment> rateLink,depthLink;
};

class Scope final : public Component
{
public:
    Scope(Processor& p,const Theme& skin) : proc(p),theme(skin) {}
    void paint(Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(theme.palette().panel); g.fillRoundedRectangle(r,5);
        const auto mid=r.getCentreY();
        g.setColour(theme.palette().border);
        g.drawHorizontalLine(roundToInt(mid),r.getX()+10,r.getRight()-10);
        for (int i=1;i<8;++i) g.drawVerticalLine(roundToInt(r.getWidth()*float(i)/8),6,r.getBottom()-6);
        Path path;
        const auto pos=proc.scopeWrite.load(std::memory_order_acquire);
        for (size_t i=0;i<proc.scope.size();i+=2)
        {
            const float v=proc.scope[(pos+i)%proc.scope.size()].load(std::memory_order_relaxed);
            const float x=10+(r.getWidth()-20)*float(i)/float(proc.scope.size()-2);
            const float y=mid-jlimit(-1.0f,1.0f,v)*(r.getHeight()*.46f);
            if (i==0) path.startNewSubPath(x,y); else path.lineTo(x,y);
        }
        g.setColour(theme.palette().accent);g.strokePath(path,PathStrokeType(1.6f));
    }
private:
    Processor& proc;
    const Theme& theme;
};

class EnvelopeDisplay final : public Component
{
public:
    EnvelopeDisplay(Processor& p,const Theme& skin) : proc(p),theme(skin)
    {
        for (const auto id : {attack,decay,sustain,release,length,oneShot})
            values[id]=proc.state.getRawParameterValue(specs[id].id);
        setTitle("ADSR envelope");
    }

    void paint(Graphics& g) override
    {
        const auto& palette=theme.palette();
        const auto bounds=getLocalBounds().toFloat();
        g.setColour(palette.panel);
        g.fillRoundedRectangle(bounds,5);
        auto plot=bounds.reduced(12,10);
        Params p {};
        for (size_t i=0;i<values.size();++i)
            if (values[i]!=nullptr) p[i]=values[i]->load(std::memory_order_relaxed);
        const float a=std::sqrt(attackSeconds(p)), d=std::sqrt(decaySeconds(p)), r=std::sqrt(releaseSeconds(p));
        const float scale=plot.getWidth()*.7f/(a+d+r);
        const float base=plot.getBottom()-13;
        const float hold=base-(base-plot.getY())*(p[oneShot]!=0 ? 0.f : unit(p[sustain]));
        const float x=plot.getX();
        const std::array<Point<float>,5> points {{{x,base},{x+a*scale,plot.getY()},
            {x+(a+d)*scale,hold},{x+(a+d)*scale+plot.getWidth()*.3f,hold},{plot.getRight(),base}}};
        Path line;
        line.startNewSubPath(points.front());
        for (size_t i=1;i<points.size();++i) line.lineTo(points[i]);
        g.setColour(palette.accent);
        g.strokePath(line,PathStrokeType(1.7f));
        const float progress=proc.envelopeDisplay.load(std::memory_order_relaxed);
        if (progress>=0.f)
        {
            const auto stage=size_t(jlimit(0,3,int(progress)));
            const auto marker=points[stage]+(points[stage+1]-points[stage])*(progress-float(stage));
            g.fillEllipse(Rectangle<float>(7.f,7.f).withCentre(marker));
        }
        g.setColour(palette.dim);
        g.setFont(11.f);
        constexpr std::array<const char*,4> labels {"Attack","Decay","Sustain","Release"};
        for (size_t i=0;i<labels.size();++i)
            g.drawText(labels[i],Rectangle<float>{x+float(i)*plot.getWidth()/4,base,plot.getWidth()/4,13.f},Justification::centred);
    }
private:
    Processor& proc;
    const Theme& theme;
    std::array<std::atomic<float>*,count> values {};
};

class PresetMenuRow final : public PopupMenu::CustomComponent
{
public:
    PresetMenuRow(String name,std::function<bool()> isSelected,std::function<void()> load)
        : PopupMenu::CustomComponent(false),text(std::move(name)),selected(std::move(isSelected)),preview(std::move(load))
    {
        setTitle(text);
    }
    void getIdealSize(int& idealWidth,int& idealHeight) override
    {
        idealWidth=142;
        idealHeight=25;
    }
    void paint(Graphics& g) override
    {
        const auto highlighted=isItemHighlighted();
        if (highlighted) g.fillAll(findColour(PopupMenu::highlightedBackgroundColourId));
        g.setColour(findColour(highlighted ? PopupMenu::highlightedTextColourId : PopupMenu::textColourId));
        g.setFont(14.f);
        auto bounds=getLocalBounds().reduced(8,0);
        if (selected()) g.fillEllipse(bounds.getX()+2.f,bounds.getCentreY()-2.f,4.f,4.f);
        bounds.removeFromLeft(15);
        g.drawFittedText(text,bounds,Justification::centredLeft,1);
    }
    void mouseUp(const MouseEvent& event) override
    {
        if (!getLocalBounds().contains(event.getPosition()) || !event.mouseWasClicked()) return;
        if (event.mods.isShiftDown())
        {
            preview();
            if (auto* window=getTopLevelComponent()) window->repaint();
        }
        else triggerMenuItem();
    }
private:
    String text;
    std::function<bool()> selected;
    std::function<void()> preview;
};

class SectionHeading final : public Label
{
    void paint(Graphics& g) override
    {
        Label::paint(g);
        g.setColour(findColour(ComboBox::outlineColourId));
        g.fillRect(0,getHeight()-1,getWidth(),1);
    }
};

class WavetableDisplay final : public Component, public SettableTooltipClient
{
public:
    WavetableDisplay(Processor& p,const Theme& skin) : proc(p),theme(skin)
    {
        setTooltip("The highlighted curve follows Table Position and Phase Warp. Faint curves show nearby frames.");
    }
    void paint(Graphics& g) override
    {
        const auto& palette=theme.palette();
        const auto value=[&](P id){return proc.state.getRawParameterValue(specs[id].id)->load(std::memory_order_relaxed);};
        const int choice=int(value(tableChoice));
        const auto imported=choice==4 ? proc.getWavetable() : nullptr;
        const float position=unit(value(table));
        const float live=proc.modulationValueFor(table);
        const float timbre=unit(value(tone));
        const float bend=unit(value(warp));
        const auto bounds=getLocalBounds();
        g.setColour(palette.panel);
        g.fillRoundedRectangle(bounds.toFloat(),5.f);
        const auto plot=bounds.reduced(18,8).withTrimmedBottom(23).toFloat();

        for (int frame=0;frame<7;++frame)
        {
            const bool selected=frame==6;
            const float scan=selected ? position : float(frame)/5.f;
            const float morph=selected && std::isfinite(live) ? unit(live) : .75f*scan+.25f*timbre;
            const float depth=(scan-.5f)*16.f;
            Path wavePath;
            for (int i=0;i<=112;++i)
            {
                const float cycle=float(i)/112.f;
                const float warped=wrap(cycle+sine(cycle)*bend*.27f);
                const float level=tableSample(choice,morph,warped,.00001f,imported.get());
                const float x=plot.getX()+cycle*plot.getWidth()+depth*.5f;
                const float y=plot.getCentreY()-jlimit(-1.3f,1.3f,level)*plot.getHeight()*.30f-depth;
                if (i==0) wavePath.startNewSubPath(x,y); else wavePath.lineTo(x,y);
            }
            g.setColour(selected ? palette.accent : palette.border);
            g.strokePath(wavePath,PathStrokeType(selected ? 2.f : 1.f));
        }
        g.setColour(palette.dim);
        g.setFont(12.f);
        const String info=choice==4 && imported==nullptr ? "No WAV loaded. Previewing Classic."
            : "Position "+String(roundToInt(position*100))+"%     Warp "+String(roundToInt(bend*100))+"%";
        g.drawText(info,bounds.withTrimmedTop(bounds.getHeight()-23).reduced(12,0),Justification::centredLeft);
    }
private:
    Processor& proc;
    const Theme& theme;
};

class PitchEnvelopeDisplay final : public Component, public SettableTooltipClient
{
public:
    PitchEnvelopeDisplay(Processor& p,const Theme& skin) : processor(p),theme(skin)
    {
        setTooltip("Drag the graph to shape the pitch drop. Horizontal sets time and vertical sets curve.");
    }
    void paint(Graphics& g) override
    {
        const auto bounds=getLocalBounds().toFloat();
        const auto plot=bounds.reduced(12.f,9.f).withTrimmedBottom(16.f);
        if (plot.isEmpty()) return;
        const auto value=[this](P id){return processor.state.getRawParameterValue(specs[id].id)->load();};
        const float time=value(pitchDecay)*.001f;
        const float curve=value(pitchCurve);
        const float amount=value(pitch)*unit(value(knock));
        const auto& palette=theme.palette();
        g.setColour(palette.panel);
        g.fillRoundedRectangle(bounds,5.f);
        Path line;
        for (int i=0;i<=120;++i)
        {
            const float f=float(i)/120.f;
            const float height=amount/48.f*pitchEnvelope(f*.6f,time,curve);
            const auto point=Point<float>(plot.getX()+f*plot.getWidth(),plot.getBottom()-height*plot.getHeight());
            if (i==0) line.startNewSubPath(point); else line.lineTo(point);
        }
        g.setColour(palette.accent);
        g.strokePath(line,PathStrokeType(2.f));
        g.setColour(palette.dim);
        g.setFont(12.f);
        g.drawText("Pitch Envelope  |  "+String(amount,1)+" st  /  "+String(time*1000.f,0)+" ms",
                   getLocalBounds().removeFromBottom(22).reduced(12,0),Justification::centredLeft);
    }
    void mouseDown(const MouseEvent& event) override
    {
        if (!event.mods.isLeftButtonDown()) return;
        processor.undo.beginNewTransaction("Edit pitch envelope");
        mouseDrag(event);
    }
    void mouseDrag(const MouseEvent& event) override
    {
        if (!event.mods.isLeftButtonDown() || getWidth()==0 || getHeight()==0) return;
        processor.set(pitchDecay,jlimit(2.f,300.f,event.position.x*300.f/float(getWidth())));
        processor.set(pitchCurve,jlimit(-100.f,100.f,100.f-event.position.y*200.f/float(getHeight())));
        repaint();
    }
private:
    Processor& processor;
    const Theme& theme;
};

class Editor final : public AudioProcessorEditor, private Timer, public FileDragAndDropTarget, public DragAndDropContainer
{
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p),proc(p),scope(p,theme),envelope(p,theme),pitchEnvelopeDisplay(p,theme),tableDisplay(p,theme)
    {
        theme.apply(proc.themeId.load());
        setLookAndFeel(&theme);
        for (int i=0;i<count;++i)
        {
            controls[size_t(i)] = std::make_unique<Control>(proc,static_cast<P>(i),[this,i]{openControlSection(static_cast<P>(i));});
            addChildComponent(*controls[size_t(i)]);
        }
        for (auto* item : {&advanced,&previous,&next,&moreFx,&octaveUp,&octaveDown,&pitchLock})
            addAndMakeVisible(*item);
        syncHeader();
        addAndMakeVisible(browser);
        addAndMakeVisible(advancedView);
        advancedView.setViewedComponent(&advancedContent,false);
        advancedView.setScrollBarsShown(true,false);
        updateScrollbar();
        for (auto* button : {&importTable,&exportAudio})
            advancedContent.addAndMakeVisible(*button);
        advancedContent.addAndMakeVisible(envelope);
        advancedContent.addAndMakeVisible(pitchEnvelopeDisplay);
        advancedContent.addAndMakeVisible(tableDisplay);
        lfoHeading.setText("LFO Routes",dontSendNotification);
        lfoHeading.setFont(Font(FontOptions(30.f).withStyle("Bold")));
        advancedContent.addAndMakeVisible(lfoHeading);
        const StringArray routeTitles {"","Target","Rate (Hz)","Depth (%)","Shape","Direction","Sync"};
        for (size_t i=1;i<routeLabels.size();++i)
        {
            routeLabels[i].setText(routeTitles[int(i)],dontSendNotification);
            advancedContent.addAndMakeVisible(routeLabels[i]);
        }
        advancedContent.addAndMakeVisible(addLfo);
        advancedContent.addAndMakeVisible(removeLfo);
        addLfo.setTooltip("Add an LFO row (maximum 16).");
        removeLfo.setTooltip("Remove the last LFO row and clear its settings.");
        addLfo.onClick=[this]
        {
            if (visibleRouteCount>=lfoRouteCount) return;
            requestedRouteCount=visibleRouteCount+1;
            refreshLfoRows();
        };
        removeLfo.onClick=[this]
        {
            if (visibleRouteCount==0) return;
            requestedRouteCount=visibleRouteCount-1;
            proc.undo.beginNewTransaction("Remove LFO route");
            for (const auto* field:lfoRouteFields)
                if (auto* parameter=proc.state.getParameter(lfoParameterId(requestedRouteCount,field)))
                {
                    parameter->beginChangeGesture();
                    parameter->setValueNotifyingHost(parameter->getDefaultValue());
                    parameter->endChangeGesture();
                }
            refreshLfoRows();
        };
        for (int i=0;i<lfoRouteCount;++i)
        {
            lfoRows[size_t(i)]=std::make_unique<LfoRouteEditor>(proc.state,i);
            advancedContent.addChildComponent(*lfoRows[size_t(i)]);
        }
        for (size_t i=0;i<engineHeadings.size();++i)
        {
            engineHeadings[i].setText(engineTitles[i],dontSendNotification);
            engineHeadings[i].setFont(Font(FontOptions(22.f).withStyle("Bold")));
            advancedContent.addAndMakeVisible(engineHeadings[i]);
        }
        for (size_t i=0;i<oscillatorTitles.size();++i)
        {
            oscillatorTitles[i].setText(i==0 ? "Osc A" : "Osc B",dontSendNotification);
            oscillatorTitles[i].setFont(Font(FontOptions(19.f).withStyle("Bold")));
            advancedContent.addAndMakeVisible(oscillatorTitles[i]);
        }
        for (size_t i=0;i<groupTitles.size();++i)
        {
            headings[i].setText(groupTitles[i],dontSendNotification);
            headings[i].setFont(Font(FontOptions(30.f).withStyle("Bold")));
            advancedContent.addAndMakeVisible(headings[i]);
        }
        addAndMakeVisible(scope);
        addAndMakeVisible(status);
        themeLabel.setText("Theme",dontSendNotification);
        themeLabel.setTooltip("Changes the interface color theme for this instance.");
        themeChoice.setTooltip(themeLabel.getTooltip());
        themeChoice.addItemList({"NightShot","X-Ray","Blood"},int(ThemeId::nightShot));
        themeChoice.setSelectedId(int(theme.id()),dontSendNotification);
        themeChoice.onChange=[this]
        {
            if (const int selected = themeChoice.getSelectedId(); selected != 0)
            {
                const auto choice=static_cast<ThemeId>(selected);
                proc.themeId.store(choice);
                if (!writeThemePreference(themePreferenceFile(),choice))
                    status.setText("Could not save theme preference",dontSendNotification);
            }
            syncTheme();
        };
        advancedContent.addAndMakeVisible(themeLabel);
        advancedContent.addAndMakeVisible(themeChoice);
        status.setColour(Label::textColourId,theme.palette().dim);
        status.setFont(Font(FontOptions(12.f)));
        advanced.onClick=[this]{selectView(!deep);};
        moreFx.onClick=[this]{selectView(true,3);};
        browser.onClick=[this]{showPresetMenu();};
        previous.onClick=[this]{stepPreset(-1);};
        next.onClick=[this]{stepPreset(1);};
        importTable.onClick=[this]{chooseFile(false);};
        exportAudio.onClick=[this]{showExportOptions();};
        moreFx.setTooltip("Opens the Advanced effects controls.");
        octaveUp.setTooltip("Raise Pitch by one octave (+12 semitones).");
        octaveDown.setTooltip("Lower Pitch by one octave (-12 semitones).");
        pitchLock.setClickingTogglesState(true);
        pitchLock.setTooltip("Keep the current Pitch when changing presets.");
        pitchLock.setTitle("Lock pitch across presets");
        pitchLock.onClick=[this]{proc.pitchLocked.store(pitchLock.getToggleState());};
        octaveUp.setTitle("Pitch up one octave");
        octaveDown.setTitle("Pitch down one octave");
        octaveUp.onClick=[this]{transposeOctave(12);};
        octaveDown.onClick=[this]{transposeOctave(-12);};
        for (size_t i=0;i<quick.size();++i)
        {
            const auto id=fxIDs[i];
            quick[i].setButtonText(fxLabels[i]);
            quick[i].setTooltip(parameterTips[id]);
            quick[i].onClick=[this,id,i]{proc.undo.beginNewTransaction(fxLabels[i]);
                proc.set(id,proc.state.getRawParameterValue(specs[id].id)->load()>0?0.f:fxDefaults[i]);};
            addAndMakeVisible(quick[i]);
        }
        selectView(false);
        setSize(1000,520);
        setResizable(true,true);
        setResizeLimits(760,490,1600,920);
        startTimerHz(40);
    }
    ~Editor() override { stopTimer(); exportDialog.reset(); chooser.reset(); setLookAndFeel(nullptr); }
    void paint(Graphics& g) override
    {
        const auto& palette = theme.palette();
        g.fillAll(palette.background);
        g.setColour(palette.ink);
        g.setFont(Font(FontOptions(24.f).withStyle("Bold")));
        g.drawText("NOISE POLLUTION",22,13,245,45,Justification::centredLeft);
        g.setColour(palette.border);
        g.drawHorizontalLine(65,20.f,float(getWidth()-20));
        if (!deep)
        {
            g.setColour(palette.border);
            g.fillRect(meter);
            const float peakValue=proc.peak.load();
            const float level=jlimit(0.f,1.f,(Decibels::gainToDecibels(peakValue,-60.f)+60.f)/60.f);
            g.setColour(peakValue>=.98f ? palette.ink : palette.accent);
            g.fillRect(meter.withTop(meter.getBottom()-roundToInt(level*float(meter.getHeight()))));
        }
    }
    void resized() override
    {
        for (auto& c:controls) c->setVisible(false);
        auto area=getLocalBounds().reduced(21,13);
        auto header=area.removeFromTop(45);
        header.removeFromLeft(248);
        advanced.setBounds(header.removeFromRight(92).reduced(2,6));
        next.setBounds(header.removeFromRight(31).reduced(2,6));
        browser.setBounds(header.removeFromRight(176).reduced(2,6));
        previous.setBounds(header.removeFromRight(31).reduced(2,6));
        area.removeFromTop(18);
        status.setBounds(area.removeFromBottom(20).removeFromLeft(area.getWidth()/2));
        advancedView.setVisible(deep);
        scope.setVisible(!deep);
        moreFx.setVisible(!deep);
        for (auto& button:quick) button.setVisible(!deep);
        if (deep)
        {
            advancedView.setBounds(area);
            layoutAdvanced(area.getWidth()-advancedView.getScrollBarThickness());
            return;
        }

        auto footer=area.removeFromBottom(78);
        const int scopeHeight=roundToInt(float(area.getHeight())*.49f);
        scope.setBounds(area.removeFromTop(scopeHeight));
        area.removeFromTop(6);
        for (int i=0;i<5;++i)
            place(static_cast<P>(knock+i),area.removeFromLeft(area.getWidth()/(5-i)).reduced(11,0));

        auto row=footer.removeFromBottom(72);
        place(engine,row.removeFromLeft(80).removeFromBottom(47).reduced(2,0));
        place(mode,row.removeFromLeft(80).removeFromBottom(47).reduced(2,0));
        place(glide,row.removeFromLeft(56).reduced(2,0));
        place(tune,row.removeFromLeft(56).reduced(2,0));
        layoutPitchButtons(row.removeFromLeft(58).removeFromBottom(42),*this);

        meter=row.removeFromRight(10).reduced(2,7);
        place(output,row.removeFromRight(62).reduced(2,0));
        place(mix,row.removeFromRight(59).reduced(2,0));
        auto buttons=row.removeFromBottom(28);
        moreFx.setBounds(buttons.removeFromRight(59).reduced(2,0));
        for (size_t i=quick.size();i>0;--i)
            quick[i-1].setBounds(buttons.removeFromRight(49).reduced(2,0));
    }
    bool isInterestedInFileDrag(const StringArray& files) override
    {
        return files.size()==1 && File(files[0]).hasFileExtension("wav");
    }
    void filesDropped(const StringArray& files,int,int) override
    {
        if (isInterestedInFileDrag(files)) status.setText(proc.importWavetable(File(files[0])),dontSendNotification);
    }
private:
    Processor& proc;
    Theme theme;
    Scope scope;
    EnvelopeDisplay envelope;
    PitchEnvelopeDisplay pitchEnvelopeDisplay;
    WavetableDisplay tableDisplay;
    Rectangle<int> meter;
    ComboBox themeChoice;
    Component advancedContent;
    Viewport advancedView;
    static constexpr std::array<const char*,5> groupTitles {"Sources and Layers","Shape and Modulation","Voice","Effects","Settings"};
    std::array<SectionHeading,groupTitles.size()> headings;
    SectionHeading lfoHeading;
    TextButton addLfo{"+"},removeLfo{"-"};
    int requestedRouteCount=0,visibleRouteCount=0;
    std::array<Label,7> routeLabels;
    std::array<std::unique_ptr<LfoRouteEditor>,lfoRouteCount> lfoRows;
    static constexpr std::array<const char*,4> engineTitles {"Analog","Wavetable","FM","Hybrid"};
    std::array<SectionHeading,engineTitles.size()> engineHeadings;
    std::array<Label,2> oscillatorTitles;
    std::array<int,groupTitles.size()> groupPositions {};
    TextButton browser;
    TextButton advanced{"Advanced"},previous{"<"},next{">"},moreFx{"More FX"},octaveUp{"+"},octaveDown{"-"},pitchLock{"Lock"},
        importTable{"Import Wavetable"},exportAudio{"Export WAV"};
    std::array<TextButton,4> quick;
    static constexpr std::array<P,4> fxIDs{destroy,crush,comp,clip};
    static constexpr std::array<float,4> fxDefaults{34,23,35,20};
    static constexpr std::array<const char*,4> fxLabels{"Drive","Crush","Comp","Clip"};
    Label status,themeLabel;
    std::array<std::unique_ptr<Control>,count> controls;
    std::unique_ptr<FileChooser> chooser;
    std::unique_ptr<AlertWindow> exportDialog;
    bool deep=false;
    File activeUserPreset;
    int activeUserProgram=-1;
    std::array<int,3> previousAvailability {-1,-1,-1};
    TooltipWindow tooltips {this,600};

    void place(P id,Rectangle<int> bounds)
    {
        auto& c=*controls[id];
        auto& parent = deep ? advancedContent : static_cast<Component&>(*this);
        if (c.getParentComponent()!=&parent) parent.addChildComponent(c);
        c.setBounds(bounds);
        c.setVisible(true);
    }
    void layoutPitchButtons(Rectangle<int> area,Component& parent)
    {
        for (auto* button:{&octaveUp,&octaveDown,&pitchLock})
        {
            if (button->getParentComponent()!=&parent) parent.addAndMakeVisible(*button);
            button->setVisible(true);
        }
        auto stack=area.removeFromLeft(22).withSizeKeepingCentre(22,42);
        octaveUp.setBounds(stack.removeFromTop(20));
        octaveDown.setBounds(stack.removeFromBottom(20));
        pitchLock.setBounds(area.withSizeKeepingCentre(34,22));
    }
    void layoutAdvanced(int width)
    {
        int y=0;
        const auto heading = [&](size_t group)
        {
            groupPositions[group]=y;
            if (group>0) y+=12;
            headings[group].setBounds(5,y,width-10,43);
            y+=52;
        };
        const auto grid = [&](std::initializer_list<P> ids,int columns=4)
        {
            const int cell=width/columns;
            int column=0, rowHeight=0;
            for (const auto id:ids)
            {
                const bool rotary=rotaryControl(id);
                const int height=rotary ? 70 : 49;
                rowHeight=jmax(rowHeight,height);
                place(id,{column*cell+5,y,cell-10,height});
                if (++column==columns)
                {
                    y+=rowHeight+3;
                    column=0;
                    rowHeight=0;
                }
            }
            if (column!=0) y+=rowHeight+3;
        };
        const auto actions = [&](std::initializer_list<TextButton*> buttons)
        {
            int x=4;
            for (auto* button:buttons)
            {
                const int buttonWidth=button==&importTable ? 133 : 113;
                button->setBounds(x,y,buttonWidth-4,27);
                x+=buttonWidth;
            }
            y+=38;
        };

        heading(0);
        grid({engine,sub,subOct,subLeveling});
        const auto engineHeading=[&](size_t section)
        {
            y+=9;
            engineHeadings[section].setBounds(5,y,width-10,31);
            y+=38;
        };
        engineHeading(0);
        grid({stringVoice,balance});
        const int half=width/2;
        oscillatorTitles[0].setBounds(5,y,half-10,25);
        oscillatorTitles[1].setBounds(half+5,y,width-half-10,25);
        y+=27;
        const std::array<P,4> a {shape,detuneA,np::width,phase};
        const std::array<P,4> b {shape2,detune,widthB,phaseB};
        for (size_t i=0;i<a.size();++i)
        {
            const int column=int(i%2)*half/2;
            const int row=y+int(i/2)*52;
            place(a[i],{column+5,row,half/2-10,49});
            place(b[i],{half+column+5,row,half/2-10,49});
        }
        y+=104;
        engineHeading(1);
        const int rightColumn=(width-half)/2;
        tableDisplay.setBounds(5,y,half-10,114);
        place(tableChoice,{half+5,y,rightColumn-10,49});
        importTable.setBounds(half+rightColumn+5,y+19,rightColumn-10,28);
        place(table,{half+5,y+53,rightColumn-10,49});
        place(warp,{half+rightColumn+5,y+53,rightColumn-10,49});
        y+=122;

        engineHeading(2);
        grid({algorithm,ratio,index,modDecay,feedback,ratio3,ratio4});

        engineHeading(3);
        grid({layer1,layer2,layer3,layer4});
        heading(1);
        grid({knock,weight,destroy,tone,length},5);
        grid({attack,decay,sustain,release});
        envelope.setBounds(5,y,width-10,94);
        y+=102;
        grid({pitch,pitchDecay,pitchCurve,transient});
        pitchEnvelopeDisplay.setBounds(5,y,width-10,112);
        y+=120;
        grid({oneShot,filterType,cutoff,resonance,
              filterEnv,keyTrack});
        y+=12;
        lfoHeading.setBounds(5,y,width-10,43);
        addLfo.setBounds(181,y+8,25,25);
        removeLfo.setBounds(211,y+8,25,25);
        y+=49;
        if (visibleRouteCount>0)
        {
            const auto routeColumns=LfoRouteEditor::columns({5,y,width-10,21});
            for (size_t i=1;i<routeLabels.size();++i) routeLabels[i].setBounds(routeColumns[i]);
            y+=21;
        }
        for (int i=0;i<visibleRouteCount;++i)
        {
            lfoRows[size_t(i)]->setBounds(5,y,width-10,32);
            y+=32;
        }
        heading(2);
        grid({mode,glide,tune,fine,bend,velocity,glideTrigger,glideLaw});
        auto pitchArea=controls[tune]->getBounds();
        const auto shortcutArea=pitchArea.removeFromRight(58).withSizeKeepingCentre(58,42);
        controls[tune]->setBounds(pitchArea);
        layoutPitchButtons(shortcutArea,advancedContent);
        heading(3);
        grid({chorus,flanger,reverb,delay});
        grid({driveMode,crush,comp,clip,protect,ceiling,mix,output,monoBelow});
        heading(4);
        themeLabel.setBounds(5,y,150,17);
        themeChoice.setBounds(5,y+19,150,27);
        y+=54;
        actions({&exportAudio});
        advancedContent.setSize(width,y);
    }
    void selectView(bool advancedMode,int group=-1)
    {
        deep=advancedMode;
        refreshLfoRows();
        advanced.setToggleState(deep,dontSendNotification);
        advanced.setTooltip(deep ? "Return to Simple" : "Open Advanced");
        updateControlAvailability();
        resized();
        if (deep && group>=0) advancedView.setViewPosition(0,groupPositions[size_t(group)]);
        repaint();
    }
    void openControlSection(P id)
    {
        if (id==weight) selectView(true,0);
        else if (id==glide || id==tune) selectView(true,2);
        else if (id==destroy || id==mix || id==output) selectView(true,3);
        else selectView(true,1);
    }

    void updateControlAvailability()
    {
        const auto value=[this](P id)
        {
            return proc.state.getRawParameterValue(specs[id].id)->load(std::memory_order_relaxed);
        };
        const int active=int(value(engine));
        const int stringModel=int(value(stringVoice));
        const std::array<int,3> availability {active,int(value(mode)),stringModel};
        if (availability==previousAvailability) return;
        previousAvailability=availability;
        const bool hybrid=active==4;
        const bool analog=active==1 || hybrid;
        const bool classicAnalog=analog && stringModel==0;
        const bool kick=active==0 || hybrid;
        const bool waveTable=active==2 || hybrid;
        const bool fm=active==3 || hybrid;
        const bool pitchSweep=kick || fm;
        tableDisplay.setAlpha(waveTable ? 1.f : .43f);

        for (int i=0;i<count;++i)
        {
            const auto id=static_cast<P>(i);
            bool applies=true;
            switch (id)
            {
                case shape: applies=kick || classicAnalog; break;
                case shape2: case balance: case width: case widthB: case detuneA: applies=classicAnalog; break;
                case phaseB: applies=classicAnalog || waveTable; break;
                case detune: applies=classicAnalog || waveTable; break;
                case stringVoice: applies=analog; break;
                case tableChoice: case table: case warp: applies=waveTable; break;
                case ratio: case index: case modDecay: case algorithm: case feedback:
                case ratio3: case ratio4: applies=fm; break;
                case layer1: case layer2: case layer3: case layer4: applies=hybrid; break;
                case pitch: case pitchDecay: case pitchCurve: applies=pitchSweep; break;
                case transient: applies=kick; break;
                default: break;
            }
            controls[size_t(i)]->setApplicable(applies);
        }
    }

    void choose(int n)
    {
        if (n<0) return;
        proc.undo.beginNewTransaction("Load preset");
        activeUserPreset=File();
        activeUserProgram=-1;
        proc.selectPreset(n);
        requestedRouteCount=0;
        refreshLfoRows();
        updateControlAvailability();
        syncHeader();
    }
    void syncHeader()
    {
        const int program=proc.getCurrentProgram();
        if (activeUserProgram!=program) activeUserPreset=File();
        const auto name=activeUserPreset==File() ? presetName(program) : activeUserPreset.getFileNameWithoutExtension();
        if (browser.getButtonText()!=name) browser.setButtonText(name);
    }
    void transposeOctave(int semitones)
    {
        const auto& spec=specs[tune];
        const float current=proc.state.getRawParameterValue(spec.id)->load(std::memory_order_relaxed);
        proc.undo.beginNewTransaction("Pitch octave");
        proc.set(tune,jlimit(spec.lo,spec.hi,current+float(semitones)));
    }
    static constexpr int hipHopFamilies[] {0,1,3,2,14,4,5,10,15,16,17,18,19,20,22,23,40,49,50};
    static constexpr int popFamilies[] {24,25,26,27,28,29,30,31,32,33,41,42};
    static constexpr int electronicFamilies[] {6,7,9,8,13,12,11,34,35,36,37,38,39,43,44,45,46,47,48,21};

    static Array<File> listUserPresets()
    {
        auto files=userPresetFolder().findChildFiles(File::findFiles,false,"*.nppreset");
        files.sort();
        return files;
    }

    void stepPreset(int direction)
    {
        Array<int> programs;
        programs.ensureStorageAllocated(presetCount);
        programs.add(initProgram);
        const auto append = [&](const auto& families)
        {
            for (int program:families)
                programs.add(program);
        };
        append(hipHopFamilies);
        append(popFamilies);
        append(electronicFamilies);

        const auto files=listUserPresets();
        const int program=proc.getCurrentProgram();
        const int userIndex=activeUserProgram==program ? files.indexOf(activeUserPreset) : -1;
        const int current=userIndex>=0 ? programs.size()+userIndex : programs.indexOf(program);
        const int total=programs.size()+files.size();
        const int nextIndex=(jmax(0,current)+direction+total)%total;
        if (nextIndex<programs.size()) choose(programs[nextIndex]);
        else openUserPreset(files[nextIndex-programs.size()]);
    }

    void showPresetMenu()
    {
        const auto safe = Component::SafePointer<Editor>(this);
        const auto category = [safe](const auto& programs)
        {
            PopupMenu group;
            for (int program:programs)
            {
                const String label=presetName(program);
                group.addCustomItem(program+1,std::make_unique<PresetMenuRow>(label,
                    [safe,program]{return safe && safe->activeUserPreset==File()
                        && safe->proc.getCurrentProgram()==program;},
                    [safe,program]{if (safe) safe->choose(program);}),nullptr,label);
            }
            return group;
        };

        PopupMenu menu;
        menu.setLookAndFeel(&theme);
        menu.addItem(initProgram+1,"Init",true,proc.getCurrentProgram()==initProgram && activeUserPreset==File());
        menu.addSubMenu("Hip Hop",category(hipHopFamilies));
        menu.addSubMenu("Pop",category(popFamilies));
        menu.addSubMenu("Electronic",category(electronicFamilies));
        enum { saveId=presetCount+1, loadId, randomizeId, firstUserId };
        PopupMenu user;
        auto files=listUserPresets();
        for (int i=0;i<files.size();++i)
            user.addItem(firstUserId+i,files[i].getFileNameWithoutExtension(),true,files[i]==activeUserPreset);
        if (files.isEmpty()) user.addItem(firstUserId,"No saved presets",false);
        menu.addSubMenu("User",user);
        menu.addSeparator();
        menu.addItem(saveId,"Save Preset");
        menu.addItem(loadId,"Load Preset");
        menu.addItem(randomizeId,"Randomize");
        menu.showMenuAsync(PopupMenu::Options().withTargetComponent(browser),
            [safe,files=std::move(files)](int result)
            {
                if (!safe || result==0) return;
                if (result<=presetCount) safe->choose(result-1);
                else if (result==saveId || result==loadId) safe->choosePatch(result==saveId);
                else if (result==randomizeId)
                {
                    safe->proc.undo.beginNewTransaction("Randomize");
                    safe->proc.randomize(0);
                }
                else if (isPositiveAndBelow(result-firstUserId,files.size()))
                    safe->openUserPreset(files[result-firstUserId]);
            });
    }
    void updateScrollbar()
    {
        auto& bar=advancedView.getVerticalScrollBar();
        bar.setColour(ScrollBar::backgroundColourId,theme.palette().panel);
        bar.setColour(ScrollBar::trackColourId,theme.palette().border);
        bar.setColour(ScrollBar::thumbColourId,theme.palette().accent);
    }
    void syncTheme()
    {
        const auto selected = proc.themeId.load();
        if (selected==theme.id()) return;
        theme.apply(selected);
        updateScrollbar();
        themeChoice.setSelectedId(int(selected),dontSendNotification);
        status.setColour(Label::textColourId,theme.palette().dim);
        sendLookAndFeelChange();
        repaint();
    }
    void refreshLfoRows()
    {
        int countToShow=requestedRouteCount;
        for (int i=0;i<lfoRouteCount;++i)
            if (lfoRows[size_t(i)]->refreshTarget()) countToShow=jmax(countToShow,i+1);
        const bool changed=countToShow!=visibleRouteCount;
        visibleRouteCount=countToShow;
        addLfo.setEnabled(visibleRouteCount<lfoRouteCount);
        removeLfo.setEnabled(visibleRouteCount>0);
        for (size_t i=1;i<routeLabels.size();++i) routeLabels[i].setVisible(visibleRouteCount>0);
        for (int i=0;i<lfoRouteCount;++i) lfoRows[size_t(i)]->setVisible(i<visibleRouteCount);
        if (changed && deep) resized();
    }
    void timerCallback() override
    {
        if (deep)
        {
            refreshLfoRows();
            if (isDragAndDropActive())
            {
                const auto pointer=advancedView.getLocalPoint(nullptr,Desktop::getMousePosition());
                if (pointer.x>=0 && pointer.x<advancedView.getWidth())
                    advancedView.autoScroll(pointer.x,pointer.y,48,30);
            }
        }
        syncHeader();
        pitchLock.setToggleState(proc.pitchLocked.load(),dontSendNotification);
        syncTheme();
        updateControlAvailability();
        for (size_t i=0;i<quick.size();++i)
            quick[i].setToggleState(proc.state.getRawParameterValue(specs[fxIDs[i]].id)->load()>0,dontSendNotification);
        for (auto id:lfoTargets)
        {
            auto& control=*controls[id];
            if (control.isShowing()) control.showModulation(proc.modulationValueFor(id));
        }
        if (deep) { envelope.repaint(); pitchEnvelopeDisplay.repaint(); tableDisplay.repaint(); }
        else { scope.repaint(); repaint(meter); }
    }
    static File userPresetFolder()
    {
        return File::getSpecialLocation(File::userDocumentsDirectory)
            .getChildFile("Noise Pollution").getChildFile("Presets");
    }
    void openUserPreset(const File& file)
    {
        MemoryBlock bytes;
        const bool loaded=file.getSize()>0 && file.getSize()<140000000 && file.loadFileAsData(bytes)
            && proc.loadUserPreset(bytes.getData(),int(bytes.getSize()));
        if (loaded)
        {
            requestedRouteCount=0;
            refreshLfoRows();
            activeUserPreset=file;
            activeUserProgram=proc.getCurrentProgram();
            updateControlAvailability();
            syncHeader();
        }
        status.setText(loaded ? "Preset loaded" : "Could not load preset",dontSendNotification);
    }
    void choosePatch(bool saving)
    {
        const auto folder=userPresetFolder();
        if (const auto result=folder.createDirectory(); result.failed())
        {
            status.setText("Could not open the User presets folder",dontSendNotification);
            return;
        }
        chooser=std::make_unique<FileChooser>(saving?"Save User Preset":"Load Noise Pollution Preset",
            saving ? folder.getChildFile("Noise Pollution.nppreset") : folder,"*.nppreset");
        chooser->launchAsync(saving ? FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles
                |FileBrowserComponent::warnAboutOverwriting : FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
            [safe=Component::SafePointer<Editor>(this),saving,folder](const FileChooser& fc)
            {
                if (!safe || fc.getResult()==File()) return;
                const auto file=fc.getResult();
                if (!saving)
                {
                    safe->openUserPreset(file);
                    return;
                }
                if (file.getParentDirectory()!=folder)
                {
                    safe->status.setText("Save inside Noise Pollution / Presets to list it under User",dontSendNotification);
                    return;
                }
                const auto destination=file.withFileExtension("nppreset");
                if (destination!=file && destination.exists())
                {
                    safe->status.setText("Choose the existing .nppreset file to replace it",dontSendNotification);
                    return;
                }
                MemoryBlock bytes;
                safe->proc.getStateInformation(bytes);
                const bool saved=bytes.getSize()>0 && destination.replaceWithData(bytes.getData(),bytes.getSize());
                if (saved)
                {
                    safe->activeUserPreset=destination;
                    safe->activeUserProgram=safe->proc.getCurrentProgram();
                    safe->syncHeader();
                }
                safe->status.setText(saved ? "Saved to User presets" : "Could not save preset",dontSendNotification);
            });
    }
    void showExportOptions()
    {
        auto* dialog=new AlertWindow("Export WAV",{},MessageBoxIconType::NoIcon,this);
        dialog->setLookAndFeel(&theme);
        dialog->addTextEditor("note",String(bassExportNote),"Root note (MIDI 0–127)");
        dialog->addTextEditor("length","1.0","Note length (seconds)");
        dialog->addTextEditor("tail","2.0","Tail length (seconds)");
        dialog->addComboBox("trim",{"Off","On"},"Trim silence");
        dialog->getComboBoxComponent("trim")->setSelectedId(1,dontSendNotification);
        dialog->addButton("Continue",1,KeyPress(KeyPress::returnKey));
        dialog->addButton("Cancel",0,KeyPress(KeyPress::escapeKey));
        exportDialog.reset(dialog);
        dialog->enterModalState(true,ModalCallbackFunction::create(
            [safe=Component::SafePointer<Editor>(this),window=Component::SafePointer<AlertWindow>(dialog)](int result)
            {
                if (!safe || !window) return;
                window->setVisible(false);
                if (result!=1) return;
                const int note=jlimit(0,127,window->getTextEditorContents("note").getIntValue());
                const float lengthSeconds=jlimit(.01f,10.f,window->getTextEditorContents("length").getFloatValue());
                const float tailSeconds=jlimit(0.f,10.f,window->getTextEditorContents("tail").getFloatValue());
                const bool trim=window->getComboBoxComponent("trim")->getSelectedId()==2;
                safe->chooseFile(true,note,lengthSeconds,tailSeconds,trim);
            }),false);
    }
    void chooseFile(bool exporting,int note=bassExportNote,float noteSeconds=1.f,float tailSeconds=2.f,bool trim=false)
    {
        const auto folder=File::getSpecialLocation(File::userDocumentsDirectory);
        chooser=std::make_unique<FileChooser>(exporting?"Export Noise Pollution WAV":"Import Wavetable WAV",
            exporting?folder.getChildFile("Noise Pollution.wav"):folder,
            "*.wav");
        chooser->launchAsync(exporting ? FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles
                |FileBrowserComponent::warnAboutOverwriting : FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
            [safe=Component::SafePointer<Editor>(this),exporting,note,noteSeconds,tailSeconds,trim](const FileChooser& fc)
            {
                if (!safe || fc.getResult()==File()) return;
                String message;
                if (exporting)
                    message=safe->proc.exportWav(fc.getResult().withFileExtension("wav"),note,noteSeconds,tailSeconds,trim) ? "Exported WAV" : "WAV export failed";
                else
                    message=safe->proc.importWavetable(fc.getResult());
                safe->status.setText(message,dontSendNotification);
            });
    }
};
}

AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new np::Processor(); }



