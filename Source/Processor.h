#pragma once
#include "Synth.h"
#include "Presets.h"
#include <limits>

namespace np {
enum class ThemeId { nightShot = 1, xRay, blood };
inline File themePreferenceFile()
{
    return File::getSpecialLocation(File::userApplicationDataDirectory)
        .getChildFile("polS Software").getChildFile("Noise Pollution").getChildFile("theme.txt");
}
inline ThemeId readThemePreference(const File& file)
{
    if (!file.existsAsFile() || file.getSize()>32) return ThemeId::nightShot;
    const auto text=file.loadFileAsString().trim();
    if (text=="2") return ThemeId::xRay;
    if (text=="3") return ThemeId::blood;
    return ThemeId::nightShot;
}
inline bool writeThemePreference(const File& file,ThemeId theme)
{
    return file.getParentDirectory().createDirectory().wasOk() && file.replaceWithText(String(int(theme)));
}

inline constexpr std::array<P,6> modulationControls {cutoff,table,tune,output,chorus,flanger};
inline constexpr float noModulation=std::numeric_limits<float>::quiet_NaN();

class Processor final : public AudioProcessor, private AsyncUpdater
{
public:
    Processor() : AudioProcessor(BusesProperties().withOutput("Output",AudioChannelSet::stereo(),true)),
        state(*this,&undo,"NoisePollution",makeLayout(preset(initProgram)))
    {
        for (auto& value:modulationDisplay) value.store(noModulation,std::memory_order_relaxed);
        formats.registerBasicFormats();
        for (int i=0; i<count; ++i) raw[size_t(i)] = state.getRawParameterValue(specs[i].id);
        for (int i=0;i<lfoRouteCount;++i)
        {
            auto& route=routes[size_t(i)];
            route.target=state.getRawParameterValue(lfoParameterId(i,"Target"));
            route.rate=state.getRawParameterValue(lfoParameterId(i,"Rate"));
            route.depth=state.getRawParameterValue(lfoParameterId(i,"Depth"));
            route.shape=state.getRawParameterValue(lfoParameterId(i,"Shape"));
            route.sync=state.getRawParameterValue(lfoParameterId(i,"Sync"));
            route.polarity=state.getRawParameterValue(lfoParameterId(i,"Polarity"));
        }
    }

    ~Processor() override { cancelPendingUpdate(); }
    const String getName() const override { return "Noise Pollution"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 11; }
    int getNumPrograms() override { return presetCount; }
    int getCurrentProgram() override { return currentProgram.load(); }
    const String getProgramName(int i) override { return isPositiveAndBelow(i,presetCount) ? presetName(i) : String(); }
    void changeProgramName(int,const String&) override {}
    void setCurrentProgram(int i) override
    {
        if (!isPositiveAndBelow(i,presetCount)) return;
        // Hosts may request a program from the audio thread.
        if (auto* manager = MessageManager::getInstanceWithoutCreating(); manager != nullptr && manager->isThisTheMessageThread())
            selectPreset(i);
        else
        { pendingProgram.store(i); triggerAsyncUpdate(); }
    }
    bool isBusesLayoutSupported(const BusesLayout& buses) const override
    {
        const auto ch = buses.getMainOutputChannelSet();
        return ch == AudioChannelSet::mono() || ch == AudioChannelSet::stereo();
    }
    void prepareToPlay(double sampleRate,int) override
    {
        dt = 1.0f/float(sampleRate);
        effectHistory.setSize(2,int(std::ceil(sampleRate*.43))+2);
        effectHistory.clear();
        effectPosition=0;
        effectPhase=0;
        monoSideFilter={};
        previousMonoNote=-1.f;
        hostTempo=120.f;
        for (auto& route:routes) route.phase=0.f;
        effectMix={};
        ambience.setSampleRate(sampleRate);
        ambience.reset();
        Reverb::Parameters ambienceSettings;
        ambienceSettings.roomSize=.35f;
        ambienceSettings.damping=.55f;
        ambienceSettings.wetLevel=1.f/3.f;
        ambienceSettings.dryLevel=0;
        ambience.setParameters(ambienceSettings);
        voices = {}; held = {}; pedal = {}; wheels.fill(8192); seq = 0;
        smoothGain = Decibels::decibelsToGain(raw[output]->load());
        smoothDrive = unit(raw[destroy]->load());
        smoothMix = unit(raw[mix]->load());
        engineMode = -1;
        previousOutput = {};
        transitionOffset = {};
        transitionRemaining = 0;
        assetsAvailable = false;
        envelopeDisplay.store(-1.f,std::memory_order_relaxed);
        for (auto& value:modulationDisplay) value.store(noModulation,std::memory_order_relaxed);
    }
    void releaseResources() override
    {
        for (auto& value:modulationDisplay) value.store(noModulation,std::memory_order_relaxed);
    }
    using AudioProcessor::processBlock;
    void processBlock(AudioBuffer<float>& buffer,MidiBuffer& midi) override
    {
        ScopedNoDenormals noDenormals;
        buffer.clear();
        Params p {};
        for (size_t i=0;i<p.size();++i) p[i]=raw[i]->load(std::memory_order_relaxed);
        bool startTransition = p != previousParams;
        previousParams = p;
        if (int(p[mode]) != engineMode)
        {
            if (engineMode != -1) { voices = {}; held = {}; }
            engineMode = int(p[mode]);
        }
        const SpinLock::ScopedTryLockType lock(assetLock);
        startTransition |= assetsAvailable != lock.isLocked();
        assetsAvailable = lock.isLocked();
        if (assetsAvailable)
        {
            if (loadedGeneration != assetGeneration)
            {
                loadedGeneration = assetGeneration;
                startTransition = true;
            }
            // The scoped lock keeps the published assets alive for the duration of this block.
            audioTable = wavetable.get();
        }
        else
        {
            audioTable = nullptr;
        }
        if (auto* hostPlayHead=getPlayHead())
            if (const auto position=hostPlayHead->getPosition())
                if (const auto tempo=position->getBpm(); tempo && std::isfinite(*tempo) && *tempo>0)
                    hostTempo.store(float(*tempo),std::memory_order_relaxed);
        readRoutes();
        Params live=p;
        if (legacyRoute>=0)
        {
            const auto& route=routes[size_t(legacyRoute)];
            live[lfoDest]=float(route.legacyTarget);
            live[lfoDepth]=route.amount*100.f;
            live[lfoRate]=route.step/dt;
            live[lfoShape]=float(route.waveform);
        }
        auto event = midi.begin();
        float maxPeak = 0;
        const float gain = Decibels::decibelsToGain(p[output]);
        const float smoothing = jmin(1.0f,dt*190);
        const float transitionStep = dt/.003f;
        const float monoCoefficient=std::tan(MathConstants<float>::pi*jmin(.45f,p[monoBelow]*dt));
        for (int i=0;i<buffer.getNumSamples();++i)
        {
            while (event != midi.end() && (*event).samplePosition <= i)
            {
                const auto message = (*event).getMessage();
                startTransition |= message.isNoteOnOrOff() || message.isPitchWheel()
                    || message.isAllSoundOff() || message.isAllNotesOff()
                    || (message.isController() && message.getControllerNumber()==64);
                handle(message,p);
                ++event;
            }
            if (activeRouteCount>0) modulate(p,live);
            float l=0,r=0,clean=0;
            for (auto& v : voices)
                if (v.note>=0)
                    v.render(live,dt,float(wheels[size_t(v.channel-1)]-8192)/8192*live[bend],audioTable,l,r,clean,
                             unit(live[phase]-p[phase]),unit(live[phaseB]-p[phaseB]),legacyPolarity);
            const float liveGain=routed[output] ? Decibels::decibelsToGain(live[output]) : gain;
            smoothGain=lerp(smoothGain,liveGain,smoothing);
            smoothDrive=lerp(smoothDrive,unit(live[destroy]),smoothing);
            smoothMix=lerp(smoothMix,unit(live[mix]),smoothing);
            // Add space to the processed voices, keeping the dedicated clean sub dry.
            applySpace(l,r,live,smoothing);
            float nextLeft=finish(l,clean,live);
            float nextRight=finish(r,clean,live);
            if (p[monoBelow]>0.f)
            {
                const float mid=.5f*(nextLeft+nextRight);
                const float side=monoSideFilter.run(.5f*(nextLeft-nextRight),monoCoefficient,1.41421356f,2);
                nextLeft=mid+side;
                nextRight=mid-side;
            }
            else monoSideFilter={};
            if (startTransition)
            {
                // Cancel the instantaneous jump, then remove the correction over 3 ms.
                transitionOffset = {previousOutput[0]-nextLeft,previousOutput[1]-nextRight};
                transitionRemaining = 1.f;
                startTransition = false;
            }
            const float left = limitOutput(nextLeft+transitionRemaining*transitionOffset[0],p);
            const float right = limitOutput(nextRight+transitionRemaining*transitionOffset[1],p);
            previousOutput = {left,right};
            transitionRemaining = jmax(0.f,transitionRemaining-transitionStep);
            buffer.setSample(0,i,buffer.getNumChannels()==1 ? .5f*(left+right) : left);
            if (buffer.getNumChannels()>1) buffer.setSample(1,i,right);
            maxPeak = jmax(maxPeak,std::abs(left),std::abs(right));
            if (++scopeDecimator == 4)
            {
                scopeDecimator = 0;
                const auto pos = scopeWrite.load(std::memory_order_relaxed);
                scope[pos].store(.5f*(left+right),std::memory_order_relaxed);
                scopeWrite.store((pos+1)%scope.size(),std::memory_order_release);
            }
        }
        peak.store(jmax(maxPeak,peak.load()*.8f));
        const Voice* latest=nullptr;
        for (const auto& voice:voices)
            if (voice.note>=0 && (latest==nullptr || voice.order>latest->order)) latest=&voice;
        envelopeDisplay.store(latest != nullptr ? latest->envelopePosition(live) : -1.f,
                              std::memory_order_relaxed);
        publishModulation(live,latest,maxPeak);
    }
    float modulationValue(size_t index) const
    {
        return modulationValueFor(modulationControls[index]);
    }
    float modulationValueFor(P id) const
    {
        return modulationDisplay[id].load(std::memory_order_relaxed);
    }
    void set(P id,float value)
    {
        if (auto* param = state.getParameter(specs[id].id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(value));
            param->endChangeGesture();
        }
    }
    void selectPreset(int n)
    {
        currentProgram.store(n);
        auto values = preset(n);
        if (pitchLocked.load()) values[tune]=raw[tune]->load();
        const float presetDepth=values[lfoDepth];
        values[lfoDepth]=0.f;
        for (int i=0;i<count;++i) set(static_cast<P>(i),values[size_t(i)]);
        for (int route=0;route<lfoRouteCount;++route)
            for (const auto* field:lfoRouteFields)
                if (auto* parameter=state.getParameter(lfoParameterId(route,field)))
                    parameter->setValueNotifyingHost(parameter->getDefaultValue());
            if (presetDepth>0.f)
        {
            const auto setRoute=[&](const char* field,float value)
            {
                auto* parameter=state.getParameter(lfoParameterId(0,field));
                parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
            };
            setRoute("Target",float(lfoTargets.size()+1)+values[lfoDest]);
            setRoute("Rate",values[lfoRate]);
            setRoute("Depth",presetDepth);
            setRoute("Shape",values[lfoShape]);
        }
    }
    void randomize(int intensity)
    {
        Random random;
        const float scale = intensity == 0 ? 12.f : intensity == 1 ? 30.f : 55.f;
        for (const auto id : { knock,weight,destroy,tone,length })
            set(id,jlimit(0.f,100.f,raw[id]->load()+scale*(random.nextFloat()*2-1)));
        if (intensity == 2)
        {
            set(engine,float(random.nextInt(5)));
            set(driveMode,float(random.nextInt(4)));
            set(lfoDepth,random.nextFloat()*50);
        }
    }
    String importWavetable(const File& file)
    {
        constexpr int maxBytes=48*1024*1024;
        MemoryBlock bytes;
        if (!file.hasFileExtension("wav") || file.getSize()<=0 || file.getSize()>maxBytes || !file.loadFileAsData(bytes))
            return "Choose a wavetable WAV under 48 MB.";
        std::shared_ptr<const AudioAsset> asset=decodeWavetable(std::move(bytes),file.getFileName());
        if (!asset) return "Use a WAV containing complete 2048-sample frames.";
        {
            const SpinLock::ScopedLockType lock(assetLock);
            wavetable.swap(asset);
            ++assetGeneration;
        }
        set(tableChoice,4.f);
        set(engine,2.f);
        return "Wavetable loaded";
    }
    std::shared_ptr<const AudioAsset> getWavetable()
    {
        const SpinLock::ScopedLockType lock(assetLock);
        return wavetable;
    }
    void getStateInformation(MemoryBlock& outputBytes) override
    {
        auto tree=state.copyState();
        tree.setProperty("program",getCurrentProgram(),nullptr);
        tree.setProperty("oscillatorLayout",1,nullptr);
        tree.setProperty("presetBank",4,nullptr);
        tree.setProperty("pitchLocked",pitchLocked.load(),nullptr);
        if (const auto asset=getWavetable())
        {
            ValueTree child("wavetable");
            child.setProperty("contents",asset->encoded.toBase64Encoding(),nullptr);
            child.setProperty("name",asset->name,nullptr);
            tree.appendChild(child,nullptr);
        }
        tree.setProperty("theme",int(themeId.load()),nullptr);
        if (auto xml=tree.createXml()) copyXmlToBinary(*xml,outputBytes);
    }
    void setStateInformation(const void* bytes,int size) override
    {
        restoreState(bytes,size,false);
    }
    bool loadUserPreset(const void* bytes,int size)
    {
        return restoreState(bytes,size,true);
    }

private:
    bool restoreState(const void* bytes,int size,bool fromPreset)
    {
        auto xml=getXmlFromBinary(bytes,size);
        if (!xml || !xml->hasTagName(state.state.getType())) return false;
        auto tree=ValueTree::fromXml(*xml);
        std::shared_ptr<const AudioAsset> restored;
        const auto child=tree.getChildWithName("wavetable");
        MemoryBlock encoded;
        if (child.isValid() && encoded.fromBase64Encoding(child["contents"].toString()))
            restored=decodeWavetable(std::move(encoded),child["name"].toString());
        if (!tree.hasProperty("oscillatorLayout"))
        {
            const auto parameter=[&](const char* id){return tree.getChildWithProperty("id",id);};
            const auto setLegacy=[&](const char* id,float value)
            {
                ValueTree entry("PARAM");
                entry.setProperty("id",id,nullptr);
                entry.setProperty("value",value,nullptr);
                tree.appendChild(entry,nullptr);
            };
            auto engineEntry=parameter("engine");
            if (engineEntry.isValid())
            {
                const int old=int(engineEntry["value"]);
                if (old>=4) engineEntry.setProperty("value",old==5 ? 4 : 0,nullptr);
            }
            setLegacy("widthB",float(parameter("width").getProperty("value",45.f)));
            setLegacy("phaseB",float(parameter("phase").getProperty("value",0.f)));
            setLegacy("tableChoice",restored ? 4.f : 0.f);
            setLegacy("detuneA",0.f);
        }
        for (const auto* id : {"root","start","end","playback","sampleGain"})
            tree.removeChild(tree.getChildWithProperty("id",id),nullptr);
        tree.removeChild(tree.getChildWithName("sample"),nullptr);
        tree.removeChild(child,nullptr);
        {
            const SpinLock::ScopedLockType lock(assetLock);
            wavetable.swap(restored);
            ++assetGeneration;
        }
        const int bank=int(tree.getProperty("presetBank",0));
        int program=int(tree.getProperty("program",bank<3 ? initProgram*10 : initProgram));
        if (bank<3)
        {
            if (bank==0 && program>=210 && program<220) program=initProgram*10;
            program=jmax(0,program)/10;
        }
        if (bank<4 && program==49) program=initProgram; // Init in the previous factory bank.
        currentProgram.store(jlimit(0,initProgram,program));
        if (!fromPreset)
            pitchLocked.store(bool(tree.getProperty("pitchLocked",false)));
        else if (pitchLocked.load())
        {
            auto pitchEntry=tree.getChildWithProperty("id","tune");
            if (pitchEntry.isValid()) pitchEntry.setProperty("value",raw[tune]->load(),nullptr);
        }
        tree.removeProperty("favorites",nullptr);
        const auto legacyTheme = tree.hasProperty("xRayTheme")
            ? (bool(tree.getProperty("xRayTheme")) ? ThemeId::xRay : ThemeId::nightShot)
            : themeId.load();
        const auto savedTheme = int(tree.getProperty("theme",int(legacyTheme)));
        themeId.store(savedTheme >= int(ThemeId::nightShot) && savedTheme <= int(ThemeId::blood)
                          ? static_cast<ThemeId>(savedTheme) : ThemeId::nightShot);
        tree.removeProperty("xRayTheme",nullptr);
        pendingProgram.store(-1);
        for (int route=0;route<lfoRouteCount;++route)
            for (const auto* field:lfoRouteFields)
            {
                const auto id=lfoParameterId(route,field);
                if (tree.getChildWithProperty("id",id).isValid()) continue;
                if (auto* parameter=state.getParameter(id))
                {
                    ValueTree entry("PARAM");
                    entry.setProperty("id",id,nullptr);
                    entry.setProperty("value",parameter->convertFrom0to1(parameter->getDefaultValue()),nullptr);
                    tree.appendChild(entry,nullptr);
                }
            }
        // Older projects stored the note-synced LFO outside the route list.
        auto oldDepth=tree.getChildWithProperty("id",specs[lfoDepth].id);
        if (oldDepth.isValid() && float(oldDepth["value"])>0.f)
            for (int route=0;route<lfoRouteCount;++route)
            {
                auto target=tree.getChildWithProperty("id",lfoParameterId(route,"Target"));
                if (int(target["value"])!=0) continue;
                const int oldTarget=jlimit(0,3,int(tree.getChildWithProperty("id",specs[lfoDest].id)["value"]));
                target.setProperty("value",int(lfoTargets.size())+oldTarget+1,nullptr);
                const auto transfer=[&](P from,const char* field)
                {
                    auto entry=tree.getChildWithProperty("id",lfoParameterId(route,field));
                    entry.setProperty("value",tree.getChildWithProperty("id",specs[from].id)
                        .getProperty("value",specs[from].initial),nullptr);
                };
                transfer(lfoRate,"Rate");
                transfer(lfoDepth,"Depth");
                transfer(lfoShape,"Shape");
                oldDepth.setProperty("value",0.f,nullptr);
                break;
            }
        for (auto id:{pitchCurve,subLeveling,monoBelow,glideTrigger,glideLaw})
            if (!tree.getChildWithProperty("id",specs[id].id).isValid())
            {
                ValueTree entry("PARAM");
                entry.setProperty("id",specs[id].id,nullptr);
                entry.setProperty("value",specs[id].initial,nullptr);
                tree.appendChild(entry,nullptr);
            }
        state.replaceState(tree);
        return true;
    }
public:
    bool exportWav(const File& file,int note,float noteSeconds,float tailSeconds,bool trim)
    {
        constexpr int rate=44100,renderBlockSize=512;
        const int hold=roundToInt(jlimit(.01f,10.f,noteSeconds)*rate);
        const int total=hold+roundToInt(jlimit(0.f,10.f,tailSeconds)*rate);
        note=jlimit(0,127,note);
        MemoryBlock snapshot;
        getStateInformation(snapshot);
        Processor offline;
        offline.setStateInformation(snapshot.getData(),int(snapshot.getSize()));
        offline.prepareToPlay(rate,renderBlockSize);
        offline.hostTempo.store(hostTempo.load(std::memory_order_relaxed),std::memory_order_relaxed);
        AudioBuffer<float> rendered(2,total), block(2,renderBlockSize);
        MidiBuffer midi;
        for (int pos=0;pos<total;pos+=renderBlockSize)
        {
            const int samples=jmin(renderBlockSize,total-pos);
            block.setSize(2,samples,false,false,true);
            midi.clear();
            if (pos==0) midi.addEvent(MidiMessage::noteOn(1,note,.9f),0);
            if (pos<=hold && hold<pos+samples) midi.addEvent(MidiMessage::noteOff(1,note),hold-pos);
            offline.processBlock(block,midi);
            for (int ch=0;ch<2;++ch) rendered.copyFrom(ch,pos,block,ch,0,samples);
        }
        int first=0,last=total;
        if (trim)
        {
            const auto quiet=[&](int index)
            {
                return jmax(std::abs(rendered.getSample(0,index)),std::abs(rendered.getSample(1,index)))<.0001f;
            };
            while (first<last-1 && quiet(first)) ++first;
            while (last>first+1 && quiet(last-1)) --last;
        }
        if (last==total)
        {
            const int fade=jmin(last-first,roundToInt(.003f*rate));
            if (fade>1) rendered.applyGainRamp(last-fade,fade,1.f,0.f);
        }
        TemporaryFile temporary(file);
        std::unique_ptr<OutputStream> stream=temporary.getFile().createOutputStream();
        if (!stream) return false;
        WavAudioFormat format;
        auto writer=format.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(rate)
            .withNumChannels(2).withBitsPerSample(24));
        if (!writer || !writer->writeFromAudioSampleBuffer(rendered,first,last-first)) return false;
        writer.reset();
        return temporary.overwriteTargetFileWithTemporary();
    }
    std::atomic<ThemeId> themeId {readThemePreference(themePreferenceFile())};
    UndoManager undo;
    AudioProcessorValueTreeState state;
    std::array<std::atomic<float>,1024> scope {};
    std::atomic<size_t> scopeWrite {0};
    std::atomic<bool> pitchLocked {false};
    std::atomic<float> peak {0}, envelopeDisplay {-1.f};
private:
    void handleAsyncUpdate() override
    {
        const int requested = pendingProgram.exchange(-1);
        if (requested >= 0) selectPreset(requested);
    }
    struct Held { unsigned order = 0; float velocity = 0; bool down = false; };
    std::array<std::array<Held,128>,16> held {};
    std::array<bool,16> pedal {};
    std::array<int,16> wheels {};
    std::array<Voice,16> voices {};
    std::array<std::atomic<float>*,count> raw {};
    std::atomic<int> currentProgram {initProgram},pendingProgram {-1};
    unsigned seq=0,assetGeneration=0,loadedGeneration=0;
    int engineMode=-1,scopeDecimator=0;
    Params previousParams {};
    std::array<float,2> previousOutput {},transitionOffset {};
    float transitionRemaining = 0;
    bool assetsAvailable = false;
    float dt=1.f/44100,smoothGain=1,smoothDrive=0,smoothMix=1;
    struct Route
    {
        std::atomic<float>* target=nullptr;
        std::atomic<float>* rate=nullptr;
        std::atomic<float>* depth=nullptr;
        std::atomic<float>* shape=nullptr;
        std::atomic<float>* polarity=nullptr;
        std::atomic<float>* sync=nullptr;
        float phase=0.f,step=0.f,amount=0.f;
        P destination=cutoff;
        int waveform=0,legacyTarget=0;
        LfoPolarity direction=LfoPolarity::bipolar;
    };
    std::array<Route,lfoRouteCount> routes {};
    std::array<int,lfoRouteCount> activeRoutes {};
    std::array<P,lfoRouteCount> routedTargets {};
    std::array<bool,count> routed {};
    int activeRouteCount=0,routedTargetCount=0,legacyRoute=-1;
    std::atomic<float> hostTempo {120.f};
    Filter monoSideFilter;
    float previousMonoNote=-1.f;
    LfoPolarity legacyPolarity=LfoPolarity::bipolar;
    std::array<std::atomic<float>,count> modulationDisplay {};

    void readRoutes()
    {
        routed.fill(false);
        activeRouteCount=routedTargetCount=0;
        legacyRoute=-1;
        legacyPolarity=LfoPolarity::bipolar;
        const float tempo=hostTempo.load(std::memory_order_relaxed);
        for (int i=0;i<lfoRouteCount;++i)
        {
            auto& route=routes[size_t(i)];
            const int selection=int(route.target->load(std::memory_order_relaxed))-1;
            route.amount=unit(route.depth->load(std::memory_order_relaxed));
            if (selection<0 || route.amount<=0) continue;
            const int division=jlimit(0,int(lfoSyncBeats.size())-1,int(route.sync->load(std::memory_order_relaxed)));
            route.step=(division==0 ? route.rate->load(std::memory_order_relaxed)
                : tempo/(60.f*lfoSyncBeats[size_t(division)]))*dt;
            route.direction=static_cast<LfoPolarity>(int(route.polarity->load(std::memory_order_relaxed)));
            if (isPositiveAndBelow(selection-int(lfoTargets.size()),int(legacyLfoTargets.size())))
            {
                legacyRoute=i;
                route.legacyTarget=selection-int(lfoTargets.size());
                route.waveform=int(route.shape->load(std::memory_order_relaxed));
                legacyPolarity=route.direction;
                continue;
            }
            if (selection>=int(lfoTargets.size())) continue;
            route.destination=lfoTargets[size_t(selection)];
            route.waveform=int(route.shape->load(std::memory_order_relaxed));
            activeRoutes[size_t(activeRouteCount++)]=i;
            if (!routed[route.destination])
            {
                routed[route.destination]=true;
                routedTargets[size_t(routedTargetCount++)]=route.destination;
            }
        }
    }

    void modulate(const Params& base,Params& live)
    {
        std::array<float,count> offsets;
        for (int i=0;i<routedTargetCount;++i) offsets[routedTargets[size_t(i)]]=0.f;
        for (int i=0;i<activeRouteCount;++i)
        {
            auto& route=routes[size_t(activeRoutes[size_t(i)])];
            offsets[route.destination]+=orientLfo(wave(route.waveform,route.phase,route.step,.5f,0.f),route.direction)*route.amount;
            route.phase=wrap(route.phase+route.step);
        }
        for (int i=0;i<routedTargetCount;++i)
        {
            const auto id=routedTargets[size_t(i)];
            const auto& spec=specs[id];
            const float excursion=offsets[id]*lfoExcursion(id);
            const float value=id==cutoff ? base[id]*std::exp2(excursion) : base[id]+excursion;
            live[id]=jlimit(spec.lo,spec.hi,value);
        }
    }

    void publishModulation(const Params& p,const Voice* voice,float maxPeak)
    {
        std::array<float,count> values;
        values.fill(noModulation);
        if (voice!=nullptr || maxPeak>1.e-5f)
            for (int i=0;i<routedTargetCount;++i)
            {
                const auto id=routedTargets[size_t(i)];
                values[id]=p[id];
            }
        if (voice!=nullptr && routed[table] && (p[engine]==2 || (p[engine]==4 && p[layer3]>0)))
            values[table]=100.f*wavetablePosition(p,voice->displayLfo);
        if (voice!=nullptr && p[lfoDepth]>0)
        {
            const float lfo=voice->displayLfo;
            switch (int(p[lfoDest]))
            {
                case 0: if (p[filterType]>0) values[cutoff]=voice->displayCutoff; break;
                case 1:
                    if (p[engine]==2 || (p[engine]==4 && p[layer3]>0))
                        values[table]=wavetablePosition(p,lfo)*100.f;
                    break;
                case 2: values[tune]=p[tune]+2.f*lfo; break;
                case 3: values[output]=p[output]+Decibels::gainToDecibels(lfoAmplitude(lfo,legacyPolarity)); break;
                default: break;
            }
        }
        if (smoothMix>.001f && maxPeak>1.e-5f)
        {
            // Show the left-channel tap sweep on each effect's amount control.
            if (!routed[chorus] && effectMix[0]>.001f && p[chorus]>0) values[chorus]=50.f*(1.f+sine(effectPhase));
            if (!routed[flanger] && effectMix[1]>.001f && p[flanger]>0) values[flanger]=50.f*(1.f+sine(effectPhase*2.f));
        }
        for (size_t i=0;i<values.size();++i)
            modulationDisplay[i].store(values[i],std::memory_order_relaxed);
    }

    AudioBuffer<float> effectHistory;
    Reverb ambience;
    int effectPosition=0;
    float effectPhase=0;
    std::array<float,4> effectMix {};

    void applySpace(float& left,float& right,const Params& p,float smoothing)
    {
        constexpr std::array<P,4> ids {chorus,flanger,reverb,delay};
        for (size_t i=0;i<ids.size();++i)
        {
            effectMix[i]=lerp(effectMix[i],unit(p[ids[i]]),smoothing);
            if (effectMix[i]<.00001f) effectMix[i]=0;
        }

        const int size=effectHistory.getNumSamples();
        if (size==0) return;
        const std::array<float,2> dry {left,right};
        std::array<float,2> wet=dry;
        const auto tap = [&](int ch,float seconds)
        {
            const float samples=jlimit(1.f,float(size-2),seconds/dt);
            const int offset=int(samples);
            const int newer=(effectPosition-offset+size)%size;
            const int older=(newer+size-1)%size;
            return lerp(effectHistory.getSample(ch,newer),effectHistory.getSample(ch,older),samples-float(offset));
        };
        for (int ch=0;ch<2;++ch)
        {
            const auto index=size_t(ch);
            const float phaseOffset=float(ch)*.25f;
            if (effectMix[0]>0)
                wet[index]=lerp(wet[index],tap(ch,.019f+.005f*sine(effectPhase+phaseOffset)),.42f*effectMix[0]);
            if (effectMix[1]>0)
                wet[index]=lerp(wet[index],tap(ch,.003f+.0024f*sine(effectPhase*2.f+phaseOffset)),.49f*effectMix[1]);
            if (effectMix[3]>0)
                wet[index]+=.55f*effectMix[3]*(tap(ch,.19f)+.38f*tap(1-ch,.38f));
            effectHistory.setSample(ch,effectPosition,dry[index]);
        }
        effectPosition=(effectPosition+1)%size;
        effectPhase=wrap(effectPhase+.31f*dt);

        if (effectMix[2]>0)
        {
            float ambientLeft=left,ambientRight=right;
            ambience.processStereo(&ambientLeft,&ambientRight,1);
            wet[0]+=.45f*effectMix[2]*ambientLeft;
            wet[1]+=.45f*effectMix[2]*ambientRight;
        }
        left=lerp(left,wet[0],smoothMix);
        right=lerp(right,wet[1],smoothMix);
    }

    AudioFormatManager formats;
    SpinLock assetLock;
    std::shared_ptr<const AudioAsset> wavetable;
    const AudioAsset* audioTable=nullptr;

    std::unique_ptr<AudioAsset> decodeWavetable(MemoryBlock bytes,String name)
    {
        std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(
            std::make_unique<MemoryInputStream>(bytes.getData(),bytes.getSize(),false)));
        if (!reader || reader->lengthInSamples<2 || reader->lengthInSamples>6000000
            || reader->sampleRate<8000 || reader->sampleRate>384000
            || reader->lengthInSamples%2048!=0) return {};
        auto asset=std::make_unique<AudioAsset>();
        asset->data.setSize(int(jlimit(1u,2u,reader->numChannels)),int(reader->lengthInSamples));
        if (!reader->read(&asset->data,0,asset->data.getNumSamples(),0,true,true)) return {};
        asset->name=std::move(name);
        for (int ch=0;ch<asset->data.getNumChannels();++ch)
        {
            auto* samples=asset->data.getWritePointer(ch);
            for (int i=0;i<asset->data.getNumSamples();++i)
                samples[i]=std::isfinite(samples[i]) ? jlimit(-2.f,2.f,samples[i]) : 0.f;
        }
        asset->encoded=std::move(bytes);
        return asset;
    }
    void monoRestore(const Params& p)
    {
        auto& v=voices[0];
        unsigned latest=0;
        int note=-1,ch=1;
        float velocityValue=0;
        for (int c=0;c<16;++c)
            for (int n=0;n<128;++n)
                if (const auto& h=held[size_t(c)][size_t(n)]; h.order>latest)
                { latest=h.order;note=n;ch=c+1;velocityValue=h.velocity; }
        if (note<0) { if (v.note>=0 && v.gate) previousMonoNote=v.current; v.off(); return; }
        if (v.note==note && v.channel==ch && v.order==latest && v.gate) return;
        if (v.note>=0 && v.gate && p[mode]==1)
        { v.note=note;v.channel=ch;v.vel=velocityValue;v.order=latest; }
        else
        {
            float start=float(note);
            if (v.note>=0 && (p[glideTrigger]==0 || v.gate)) start=v.current;
            if (p[glideTrigger]==2 && previousMonoNote>=0.f)
                start=v.note>=0 ? v.current : previousMonoNote;
            v.begin(note,ch,velocityValue,latest,p,start);
        }
        previousMonoNote=float(note);
    }
    void handle(const MidiMessage& m,const Params& p)
    {
        if (m.getChannel()==0) return;
        const int c=m.getChannel()-1;
        const bool poly=p[mode]==2;
        if (m.isPitchWheel()) { wheels[size_t(c)]=m.getPitchWheelValue();return; }
        if (m.isNoteOn())
        {
            const int n=m.getNoteNumber();
            const float vel=m.getFloatVelocity();
            held[size_t(c)][size_t(n)]={++seq,vel,true};
            if (!poly) { monoRestore(p);return; }
            auto it=std::find_if(voices.begin(),voices.end(),[](const auto& v){return v.note<0;});
            if (it==voices.end()) it=std::min_element(voices.begin(),voices.end(),
                [](const auto& a,const auto& b){return a.gate==b.gate?a.order<b.order:!a.gate;});
            it->begin(n,c+1,vel,seq,p,float(n));
            return;
        }
        if (m.isNoteOff())
        {
            const auto n=m.getNoteNumber();
            auto& h=held[size_t(c)][size_t(n)];
            h.down=false;
            if (!pedal[size_t(c)])
            {
                h={};
                if (poly)
                {
                    for (auto& v:voices) if (v.note==n && v.channel==c+1) v.off();
                }
                else monoRestore(p);
            }
            return;
        }
        const bool sustainSwitch=m.isController() && m.getControllerNumber()==64;
        if (!sustainSwitch && !m.isAllNotesOff() && !m.isAllSoundOff()) return;
        pedal[size_t(c)]=sustainSwitch && m.getControllerValue()>=64;
        if (pedal[size_t(c)]) return;
        for (auto& h:held[size_t(c)]) if (!sustainSwitch || !h.down) h={};
        for (auto& v:voices)
        {
            if (v.note<0 || v.channel!=c+1 || held[size_t(c)][size_t(v.note)].order!=0) continue;
            if (m.isAllSoundOff()) v={}; else if (poly) v.off();
        }
        if (!poly) monoRestore(p);
    }
    float finish(float dry,float clean,const Params& p) const
    {
        float wet=dry;
        if (smoothDrive>.0001f)
        {
            const float x=dry*(1+smoothDrive*11);
            float shaped=0;
            switch (int(p[driveMode]))
            {
                case 1: shaped=jlimit(-.8f,.8f,x); break;
                case 2: shaped=1-4*std::abs(wrap(x*.25f+.25f)-.5f); break;
                case 3: shaped=std::copysign(1-std::exp(-std::abs(x)*2.4f),x);break;
                default: shaped=std::tanh(x);break;
            }
            wet=lerp(dry,shaped*.77f,smoothDrive);
        }
        if (p[crush]>0)
        {
            const float levels=std::exp2(15-13*unit(p[crush]));
            wet=std::round(wet*levels)/levels;
        }
        const float threshold=.7f-.55f*unit(p[comp]);
        if (p[comp]>0 && std::abs(wet)>threshold)
            wet=std::copysign(threshold+(std::abs(wet)-threshold)/(1+5*unit(p[comp])),wet);
        if (p[clip]>0)
        {
            const float limit=1-.85f*unit(p[clip]);
            wet=jlimit(-limit,limit,wet);
        }
        const float value=(lerp(dry,wet,smoothMix)+clean)*smoothGain;
        return limitOutput(value,p);
    }
    static float limitOutput(float value,const Params& p)
    {
        return p[ceiling]>0 ? jlimit(-.985f,.985f,value) : value;
    }
};
}

