#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <cmath>

namespace np {
using namespace juce;
enum P { engine, knock, weight, destroy, tone, length, glide, tune, mode, mix, output,
 shape, shape2, balance, detune, width, phase, pitch, pitchDecay, transient, sub, subOct,
 attack, decay, sustain, release, cutoff, resonance, filterType, filterEnv, keyTrack,
 table, warp, ratio, index, modDecay, algorithm, feedback, ratio3, ratio4,
 layer1, layer2, layer3, layer4,
 lfoRate, lfoDepth, lfoDest, lfoShape, driveMode, crush, comp, clip, protect, ceiling,
 fine, bend, velocity, oneShot, chorus, flanger, reverb, delay, stringVoice, detuneA, widthB, phaseB, tableChoice, pitchCurve, subLeveling, monoBelow, glideTrigger, glideLaw, count };
struct Spec { const char* id; const char* label; float lo, hi, initial, step; const char* choices = nullptr; };
inline constexpr Spec specs[] {
 {"engine","Engine",0,4,0,1,"808|Analog|Wavetable|FM|Hybrid"},
 {"knock","Transient",0,100,37,1},{"weight","Sub",0,100,55,1},{"destroy","Drive",0,100,0,1},
 {"tone","Tone",0,100,47,1},{"length","Length",0,100,55,1},{"glide","Glide (ms)",0,1000,0,1},
 {"tune","Pitch",-48,48,0,1},{"voiceMode","Voice",0,2,0,1,"Mono|Legato|Poly"},
 {"mix","FX Mix",0,100,100,1},{"out","Out",-60,12,0,.1f},
 {"shape","Oscillator A",0,5,0,1,"Sine|Triangle|Saw|Square|Pulse|Noise"},
 {"shape2","Oscillator B",0,5,2,1,"Sine|Triangle|Saw|Square|Pulse|Noise"},
 {"balance","Oscillator B Mix",0,100,30,1},{"detune","Osc B Detune (cents)",0,50,9,.1f},
 {"width","Osc A Pulse Width",10,90,45,1},{"phase","Osc A Phase",0,100,0,1},
 {"pitch","Pitch Drop (st)",0,48,18,.1f},{"pitchDecay","Pitch Decay (ms)",2,300,32,1},
 {"transient","Attack Noise",0,100,20,1},{"sub","Sub Level",0,100,35,1},{"subOct","Sub Octave",-2,0,0,1},
 {"attack","Attack (ms)",1,500,4,1},{"decay","Decay (ms)",10,4000,775,1},
 {"sustain","Sustain",0,100,35,1},{"release","Release (ms)",5,3000,150,1},
 {"cutoff","Cutoff (Hz)",35,18000,2300,1},{"resonance","Resonance",0,93,12,1},
 {"filterType","Filter",0,4,1,1,"Bypass|Low Pass|High Pass|Band Pass|Notch"},
 {"filterEnv","Filter Envelope",-100,100,32,1},{"keyTrack","Key Tracking",0,100,15,1},
 {"table","Table Position",0,100,32,1},{"warp","Phase Warp",0,100,0,1},
 {"ratio","FM Ratio",.25f,16,1.5f,.01f},{"index","FM Index",0,12,2.7f,.01f},
 {"modDecay","Modulator Decay (ms)",4,2000,105,1},
 {"algorithm","FM Algorithm",0,3,0,1,"Two Operator|Four Operator Stack|Dual Stacks|Parallel Modulators"},
 {"feedback","FM Feedback",0,80,0,1},{"ratio3","Operator 3 Ratio",.25f,16,2,.01f},
 {"ratio4","Operator 4 Ratio",.25f,16,3,.01f},
 {"layer1","Hybrid 808",0,100,45,1},{"layer2","Hybrid Analog",0,100,0,1},
 {"layer3","Hybrid Wavetable",0,100,35,1},{"layer4","Hybrid FM",0,100,25,1},
 {"lfoRate","LFO Rate (Hz)",.05f,24,1.4f,.01f},{"lfoDepth","LFO Depth",0,100,0,1},
 {"lfoDest","LFO Target",0,3,0,1,"Cutoff|Table Position|Pitch|Amplitude"},
 {"lfoShape","LFO Shape",0,3,0,1,"Sine|Triangle|Saw|Square"},
 {"driveMode","Drive Mode",0,3,0,1,"Soft Saturation|Hard Clip|Wavefold|Fuzz"},
 {"crush","Bit Crush",0,100,0,1},{"comp","Compression",0,100,0,1},{"clip","Clipping",0,100,0,1},
 {"protect","Clean Sub",0,1,1,1,"Off|On"},{"ceiling","Safety Limiter",0,1,1,1,"Off|On"},
 {"fine","Fine Tune (cents)",-100,100,0,1},{"bend","Bend Range",0,48,2,1},
 {"velocity","Velocity Sensitivity",0,100,38,1},{"oneShot","Envelope Trigger",0,1,0,1,"Gate|One Shot"},
 {"chorus","Chorus",0,100,0,1},{"flanger","Flanger",0,100,0,1},
 {"reverb","Reverb",0,100,0,1},{"delay","Delay",0,100,0,1},
 {"stringVoice","String Voice",0,2,0,1,"Off|Electric Bass|Acoustic Bass"},
 {"detuneA","Osc A Detune (cents)",0,50,0,.1f},
 {"widthB","Osc B Pulse Width",10,90,45,1},{"phaseB","Osc B Phase",0,100,0,1},
 {"tableChoice","Wavetable",0,4,0,1,"Classic|Hollow|Glass|Growl|Imported"},
 {"pitchCurve","Pitch Curve",-100,100,0,1},
 {"subLeveling","Sub Leveling",0,100,0,1},
 {"monoBelow","Mono Below (Hz)",0,300,0,1},
 {"glideTrigger","Glide Trigger",0,2,0,1,"Legacy|Fingered|Always"},
 {"glideLaw","Glide Timing",0,2,0,1,"Legacy|Fixed Time|Fixed Rate"}
};
static_assert(std::size(specs) == count);
using Params = std::array<float, count>;
inline constexpr int lfoRouteCount=16;
enum class LfoPolarity { bipolar, positive, negative };
inline constexpr std::array<const char*,4> legacyLfoTargets {"Cutoff (Hz)","Table Position","Pitch","Amplitude"};
inline float orientLfo(float waveValue,LfoPolarity polarity)
{
    const float wave=jlimit(-1.f,1.f,waveValue);
    if (polarity==LfoPolarity::positive) return .5f*(wave+1.f);
    if (polarity==LfoPolarity::negative) return .5f*(wave-1.f);
    return wave;
}
inline float lfoAmplitude(float value,LfoPolarity polarity)
{
    return polarity==LfoPolarity::bipolar ? 1.f-.5f*std::abs(value) : 1.f+.5f*value;
}
inline constexpr const char* lfoRouteFields[] {"Target","Rate","Depth","Shape","Polarity","Sync"};
inline constexpr std::array lfoTargets {
    knock,weight,destroy,tone,length,glide,tune,mix,output,balance,detune,width,phase,
    pitch,pitchDecay,transient,sub,subOct,attack,decay,sustain,release,cutoff,resonance,
    filterEnv,keyTrack,table,warp,ratio,index,modDecay,feedback,ratio3,ratio4,layer1,layer2,
    layer3,layer4,crush,comp,clip,fine,bend,velocity,chorus,flanger,reverb,delay,detuneA,widthB,phaseB
};

inline const StringArray& lfoSyncNames()
{
    static const StringArray names {"Hz","1 bar","1/2","1/4","1/8","1/16","1/32","1/8T","1/16T"};
    return names;
}
inline constexpr std::array<float,9> lfoSyncBeats {0.f,4.f,2.f,1.f,.5f,.25f,.125f,1.f/3.f,1.f/6.f};
inline float pitchEnvelope(float seconds,float duration,float curve)
{
    const float progress=seconds/duration;
    return std::exp(-(curve==0.f ? progress : std::pow(progress,std::exp2(curve*.02f))));
}

inline String lfoParameterId(int route,const char* setting)
{
    return "routeLfo"+String(route+1)+setting;
}
inline StringArray lfoTargetNames()
{
    StringArray names {"Off"};
    for (auto parameter:lfoTargets) names.add(specs[parameter].label);
    for (const auto* label:legacyLfoTargets) names.add(label);
    return names;
}
inline float lfoExcursion(P parameter)
{
    if (parameter==tune) return 12.f;
    if (parameter==output) return 9.f;
    if (parameter==cutoff) return 3.f;
    return (specs[parameter].hi-specs[parameter].lo)*.5f;
}

inline AudioProcessorValueTreeState::ParameterLayout makeLayout(const Params& defaults)
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    for (size_t i=0;i<std::size(specs);++i)
    {
        const auto& s = specs[i];
        const ParameterID id { s.id, 1 };
        if (s.choices != nullptr)
            layout.add(std::make_unique<AudioParameterChoice>(id, s.label,
                StringArray::fromTokens(s.choices, "|", ""), int(defaults[i])));
        else
        {
            NormalisableRange<float> range(s.lo, s.hi, s.step);
            if (s.hi >= 500 && s.lo >= 0) range.setSkewForCentre(s.lo + (s.hi - s.lo) * .22f);
            layout.add(std::make_unique<AudioParameterFloat>(id, s.label, range, defaults[i]));
        }
    }
    const auto targets=lfoTargetNames();
    const StringArray shapes {"Sine","Triangle","Saw","Square"};
    for (int route=0;route<lfoRouteCount;++route)
    {
        const String prefix="LFO "+String(route+1)+" ";
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID{lfoParameterId(route,"Target"),2},
            prefix+"Target",targets,0));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{lfoParameterId(route,"Rate"),2},
            prefix+"Rate (Hz)",NormalisableRange<float>(.05f,24.f,.01f),1.f));
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{lfoParameterId(route,"Depth"),2},
            prefix+"Depth",NormalisableRange<float>(0.f,100.f,1.f),0.f));
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID{lfoParameterId(route,"Shape"),2},
            prefix+"Shape",shapes,0));
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID{lfoParameterId(route,"Polarity"),3},
            prefix+"Direction",StringArray{"Bipolar","Positive","Negative"},0));
        layout.add(std::make_unique<AudioParameterChoice>(ParameterID{lfoParameterId(route,"Sync"),4},
            prefix+"Sync",lfoSyncNames(),0));
    }
    return layout;
}
inline float unit(float value) { return value * .01f; }
inline float lerp(float a, float b, float mixValue) { return a + (b - a) * mixValue; }
inline float wrap(float p) { return p - std::floor(p); }
inline float sine(float p) { return std::sin(MathConstants<float>::twoPi * p); }
inline float hz(float midi) { return 440.0f * std::exp2((midi - 69.0f) / 12.0f); }
}
