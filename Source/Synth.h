#pragma once
#include "Parameters.h"

namespace np {
struct AudioAsset
{
    AudioBuffer<float> data;
    MemoryBlock encoded;
    String name;

    float at(int channel, float position) const
    {
        const int first = jlimit(0, data.getNumSamples()-2, int(position));
        const auto* samples = data.getReadPointer(jmin(channel, data.getNumChannels()-1));
        return lerp(samples[first], samples[first+1], jlimit(0.0f, 1.0f, position - float(first)));
    }
};

inline float blep(float p, float step)
{
    if (p < step) { p /= step; return p + p - p*p - 1; }
    if (p > 1-step) { p = (p-1)/step; return p*p + p + p + 1; }
    return 0;
}

inline float wave(int type, float p, float step, float duty, float noise)
{
    switch (type)
    {
        case 0: return sine(p);
        case 1: return 1 - 4*std::abs(p-.5f);
        case 2: return 2*p - 1 - blep(p,step);
        case 3: duty = .5f; [[fallthrough]];
        case 4: return (p < duty ? 1.0f : -1.0f) + blep(p,step) - blep(wrap(p-duty),step);
        default: return noise;
    }
}

inline float wavetablePosition(const Params& p,float lfo=0.f)
{
    return jlimit(0.f,1.f,.75f*unit(p[table])+.25f*unit(p[tone])+(p[lfoDest]==1 ? .45f*lfo : 0.f));
}

inline float tableSample(int selection,float position,float cycle,float increment,const AudioAsset* imported)
{
    if (selection==4 && imported!=nullptr)
    {
        constexpr int frameSize=2048;
        const int frames=imported->data.getNumSamples()/frameSize;
        const float frame=position*float(frames-1);
        const int first=int(frame), next=jmin(frames-1,first+1);
        const float offset=cycle*float(frameSize-1);
        return lerp(imported->at(0,float(first*frameSize)+offset),
                    imported->at(0,float(next*frameSize)+offset),frame-float(first));
    }
    const float base=sine(cycle);
    const auto partial=[=](int harmonic)
    {
        return sine(cycle*float(harmonic))*jlimit(0.f,1.f,(.48f-increment*float(harmonic))*20.f);
    };
    switch (selection)
    {
        case 1: return .67f*base+position*(.38f*partial(3)+.21f*partial(5)+.11f*partial(7));
        case 2: return .60f*base+.17f*partial(2)+position*(.31f*partial(4)+.23f*partial(7)+.12f*partial(11));
        case 3: return .53f*base+lerp(.27f*partial(2)+.18f*partial(3),
                    -.28f*partial(2)+.37f*partial(5)+.19f*partial(9),position);
        default:
        {
            const float harmonics=.53f*base+.25f*sine(cycle*2)+.14f*sine(cycle*3)+.1f*sine(cycle*5);
            return position<.5f ? lerp(base,harmonics,2*position)
                : lerp(harmonics,wave(2,cycle,increment,.5f,0),2*position-1);
        }
    }
}

inline float pluckedBass(bool acoustic,float phase,float step,float age,float noise)
{
    // Higher string modes lose energy sooner, leaving a stable fundamental.
    const float warmth=std::exp(-age*(acoustic ? 4.f : 2.6f));
    const float bite=std::exp(-age*(acoustic ? 24.f : 15.f));
    const float partials=(acoustic ? .29f : .36f)*sine(2.f*phase)
                        +(acoustic ? .21f : .25f)*sine(3.f*phase)
                        +(acoustic ? .07f : .16f)*sine(4.f*phase);
    const float upper=sine(5.f*phase)*.10f+sine(7.f*phase)*.056f;
    const float damping=jlimit(0.f,1.f,(.065f-step)*40.f);
    const float contact=noise*std::exp(-age*160.f)*(acoustic ? .075f : .035f);
    return .62f*sine(phase)+damping*(partials*warmth+upper*bite)+contact;
}

struct Filter
{
    float i1 = 0, i2 = 0;
    float run(float x, float g, float k, int kind)
    {
        if (kind == 0) return x;
        const float v1 = (i1 + g*(x-i2))/(1+g*(g+k));
        const float v2 = i2+g*v1;
        i1 = 2*v1-i1; i2 = 2*v2-i2;
        switch (kind)
        {
            case 1: return v2;
            case 2: return x-k*v1-v2;
            case 3: return v1*k;
            default: return x-k*v1;
        }
    }
};

inline float envelopeTimeScale(const Params& p) { return std::exp2(4*(unit(p[length])-.55f)); }
inline float attackSeconds(const Params& p) { return .001f*jmax(3.f,p[attack]); }
inline float decaySeconds(const Params& p) { return .001f*p[decay]*envelopeTimeScale(p); }
inline float releaseSeconds(const Params& p) { return .001f*jmax(5.f,p[release]*envelopeTimeScale(p)); }

struct Voice
{
    std::array<float, 8> phaseState {};
    std::array<Filter, 2> filters {};
    int note = -1, channel = 1;
    bool gate = false;
    unsigned order = 0, noiseState = 0x873abad9;
    float current = 0, vel = 0, age = 0, amp = 0, atRelease = 0, releaseAge = 0;
    float glideStart=0.f, glideElapsed=0.f, glideTarget=-1.f;
    float fmLast = 0, displayLfo = 0, displayCutoff = 0;

    float envelopePosition(const Params& p) const
    {
        if (note<0) return -1.f;
        if (!gate) return 3.f+jlimit(0.f,1.f,releaseAge/releaseSeconds(p));
        const auto attackTime=attackSeconds(p);
        if (age<attackTime) return age/attackTime;
        return 1.f+jlimit(0.f,1.f,(age-attackTime)/decaySeconds(p));
    }

    void begin(int n, int midiChannel, float v, unsigned serial, const Params& p, float from)
    {
        *this = {};
        phaseState.fill(wrap(unit(p[phase])));
        phaseState[1]=wrap(unit(p[phaseB]));
        phaseState[6]=phaseState[0];
        note = n; channel = midiChannel; vel = v; gate = true; order = serial; current = from;
        noiseState += serial;
    }

    void off() { if (gate) { gate = false; atRelease = amp; releaseAge = 0; } }

    void render(const Params& p, float dt, float bendValue, const AudioAsset* wavetable, float& left, float& right, float& clean,
                float phaseOffsetA=0.f,float phaseOffsetB=0.f,LfoPolarity polarity=LfoPolarity::bipolar)
    {
        if (note < 0) return;
        const int e = int(p[engine]);
        const float timeScale = envelopeTimeScale(p);
        const float attackTime = attackSeconds(p);
        const float decayTime = decaySeconds(p);
        const float sustainLevel = p[oneShot] != 0 ? 0 : unit(p[sustain]);
        if (gate)
        {
            if (age < attackTime) amp = age/attackTime;
            else amp = lerp(1.0f, sustainLevel, jmin(1.0f,(age-attackTime)/decayTime));
        }
        else
        {
            releaseAge += dt;
            amp = atRelease*jmax(0.0f, 1-releaseAge/releaseSeconds(p));
        }
        if (age >= attackTime && amp <= 0) { note = -1; return; }

        const float target = float(note);
        if (p[glide]<=0.f) { current=target; glideTarget=-1.f; }
        else if (p[glideLaw]==0) current=lerp(current,target,1-std::exp(-dt/(.00022f*p[glide])));
        else
        {
            if (glideTarget!=target)
            {
                glideTarget=target;
                glideStart=current;
                glideElapsed=0.f;
            }
            glideElapsed+=dt;
            const float duration=.001f*p[glide]*(p[glideLaw]==2 ? std::abs(target-glideStart)/12.f : 1.f);
            current=lerp(glideStart,target,jmin(1.f,glideElapsed/jmax(dt,duration)));
        }
        const float punch = unit(p[knock]);
        const auto lfoValue=orientLfo(wave(int(p[lfoShape]),wrap(age*p[lfoRate]),p[lfoRate]*dt,.5f,0),polarity)*unit(p[lfoDepth]);
        displayLfo=lfoValue;
        const float pitchTransient = (e == 0 || e == 3 || e == 4)
            ? p[pitch]*punch*pitchEnvelope(age,.001f*p[pitchDecay],p[pitchCurve]) : 0.0f;
        const float midi = current + p[tune] + unit(p[fine]) + bendValue;
        const float increment = jlimit(.000001f,.45f,hz(midi + pitchTransient + (p[lfoDest] == 2 ? lfoValue*2 : 0))*dt);
        const float bStep = jmin(.45f, increment*std::exp2(p[detune]/1200));
        noiseState = noiseState*1664525u+1013904223u;
        const float noise = float(noiseState >> 8)*(2.0f/16777216.0f)-1.0f;
        const float mainPhase=wrap(phaseState[0]+phaseOffsetA);
        const float phaseA=wrap(phaseState[6]+phaseOffsetA);
        const float phaseB=wrap(phaseState[1]+phaseOffsetB);
        const float aStep=jmin(.45f,increment*std::exp2(p[detuneA]/1200));
        const float analogA = wave(int(p[shape]),phaseA,aStep,unit(p[width]),noise);
        const float analogB = wave(int(p[shape2]),phaseB,bStep,unit(p[widthB]),noise);
        const float kick = lerp(sine(mainPhase),wave(1,mainPhase,increment,.5f,0),int(p[shape]) == 1 ? .85f : .13f*unit(p[tone]))
            + noise*.48f*unit(p[transient])*punch*std::exp(-age/.009f);
        std::array<float, 2> signal {};
        float fm = 0;
        if (e == 3 || e == 4)
        {
            const float envelope = std::exp(-age/(.001f*p[modDecay]*timeScale));
            const float modulation = p[index]*(.24f + .55f*unit(p[tone]) + punch*envelope*vel);
            const float op2 = sine(phaseState[2] + fmLast*unit(p[feedback])*.35f);
            const float op3 = sine(phaseState[3]);
            const float op4 = sine(phaseState[4]);
            fmLast = op2;
            switch (int(p[algorithm]))
            {
                case 1: fm = sine(mainPhase + modulation*sine(phaseState[2]+.65f*sine(phaseState[3]+.5f*op4))); break;
                case 2: fm = .63f*sine(mainPhase+modulation*op2)+.37f*sine(phaseState[3]+modulation*.4f*op4); break;
                case 3: fm = sine(mainPhase+modulation*(.55f*op2+.28f*op3+.17f*op4)); break;
                default: fm = sine(mainPhase+modulation*op2); break;
            }
        }
        const bool stringModel=(e==1 || e==4) && p[stringVoice]>0;
        const float stringSample=stringModel
            ? pluckedBass(p[stringVoice]==2,mainPhase,increment,age,noise) : 0.f;
        for (int ch = 0; ch < 2; ++ch)
        {
            const float stereo = ch == 0 ? -1.0f : 1.0f;
            const float analog = stringModel ? stringSample
                : lerp(analogA,analogB,unit(p[balance])*(1+stereo*.18f))*.8f;
            float tab = 0;
            if (e == 2 || e == 4)
            {
                const float position=wavetablePosition(p,lfoValue);
                const float tablePhase=wrap(mainPhase+sine(mainPhase)*unit(p[warp])*.27f+stereo*.07f*sine(phaseB-mainPhase));
                tab=tableSample(int(p[tableChoice]),position,tablePhase,increment,wavetable);
            }
            switch (e)
            {
                case 0: signal[size_t(ch)] = kick; break;
                case 1: signal[size_t(ch)] = analog; break;
                case 2: signal[size_t(ch)] = tab; break;
                case 3: signal[size_t(ch)] = fm; break;
                default:
                {
                    const float l4 = unit(p[layer4]);
                    signal[size_t(ch)] = (kick*unit(p[layer1])+analog*unit(p[layer2])+tab*unit(p[layer3])
                        +fm*l4)
                        / jmax(1.0f,unit(p[layer1]+p[layer2]+p[layer3]+p[layer4]));
                    break;
                }
            }
        }
        phaseState[0] = wrap(phaseState[0]+increment);
        phaseState[6] = wrap(phaseState[6]+aStep);
        phaseState[1] = wrap(phaseState[1]+bStep);
        phaseState[2] = wrap(phaseState[2]+jmin(.45f,increment*p[ratio]));
        phaseState[3] = wrap(phaseState[3]+jmin(.45f,increment*p[ratio3]));
        phaseState[4] = wrap(phaseState[4]+jmin(.45f,increment*p[ratio4]));
        phaseState[5] = wrap(phaseState[5]+increment*std::exp2(p[subOct]));
        const float level = amp*lerp(1.0f,vel,unit(p[velocity]))*.54f
            *(p[lfoDest] == 3 ? lfoAmplitude(lfoValue,polarity) : 1);
        const float leveling=p[subLeveling]>0.f
            ? lerp(1.f,jlimit(.65f,1.6f,std::exp2((36.f-midi-p[subOct])*.35f/12.f)),unit(p[subLeveling]))
            : 1.f;
        const float low=sine(phaseState[5])*level*unit(p[weight])*unit(p[sub])*leveling;
        float cutoffHz = p[cutoff]*std::exp2(4*(unit(p[tone])-.47f)
            + 3*unit(p[filterEnv])*punch*std::exp(-age/.11f)
            + (midi-36)*unit(p[keyTrack])/12 + (p[lfoDest]==0 ? 3*lfoValue : 0));
        cutoffHz = jlimit(20.0f,.42f/dt,cutoffHz);
        displayCutoff=cutoffHz;
        const float g = std::tan(MathConstants<float>::pi*cutoffHz*dt);
        const float k = 2.0f-1.97f*unit(p[resonance]);
        left += filters[0].run(signal[0]*level,g,k,int(p[filterType]));
        right += filters[1].run(signal[1]*level,g,k,int(p[filterType]));
        if (p[protect] > 0) clean += low;
        else { left += low; right += low; }
        age += dt;
    }
};
}
