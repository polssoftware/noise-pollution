#pragma once
#include "Parameters.h"

namespace np {
inline constexpr int bassExportNote = 36; // C, approximately 65.4 Hz at zero transpose.
struct Patch
{
    const char* name; int source, oscillator, second, voice, distortion;
    float hit, bass, dirt, bright, tail, filter, res, drift, fmRatio, fmIndex, sustainLevel;
};
inline constexpr Patch patches[] {
 {"Trap",0,0,2,0,0,62,86,13,37,72,1350,5,0,1,0,23},
 {"Drill",0,0,2,1,1,41,91,21,43,91,2200,7,178,1,0,59},
 {"Pluggnb",0,0,0,1,0,19,79,7,27,79,880,5,87,1,0,43},
 {"Rage",4,2,3,1,2,54,73,65,72,75,4700,19,84,2,3.7f,67},
 {"West Coast",1,4,0,1,0,47,68,9,53,59,950,33,81,1,0,62},
 {"G-Funk",1,3,1,1,0,29,57,7,59,69,1400,42,139,1,0,72},
 {"Deep House",1,1,0,0,0,43,68,8,34,36,720,29,0,1,0,13},
 {"Tech House",1,2,4,0,1,53,82,17,38,48,1040,17,0,1,0,31},
 {"Acid",1,2,3,1,1,78,36,31,42,34,365,89,42,1,0,17},
 {"Bass House",2,2,3,0,2,65,66,46,68,44,3200,29,0,1,0,27},
 {"Log",4,0,0,0,0,56,68,3,31,44,880,9,0,1.5f,.42f,0},
 {"UKG",3,0,2,1,0,49,78,10,43,47,1900,20,37,2,3.8f,23},
 {"Reese",4,2,2,1,0,18,66,20,51,77,2500,13,67,1,0,71},
 {"Neuro",2,2,3,1,2,38,69,55,63,64,3300,50,52,1,0,63},
 {"Hyperpop",4,3,2,2,3,58,56,44,77,55,5700,22,0,3,3.9f,49},
 // Hip Hop expansion
 {"Rnb",1,1,0,1,0,18,78,4,25,72,940,9,86,1,0,69},
 {"Glo",4,0,3,1,1,65,90,67,62,74,2380,12,65,2,2.1f,60},
 {"Phonk",0,0,2,1,1,76,86,68,39,64,1540,12,48,1,0,41},
 {"Trap Metal",4,2,5,0,3,84,92,83,79,64,4160,22,0,2,4.2f,48},
 {"Jerk",0,0,0,0,1,67,90,36,43,28,1380,6,0,1,0,10},
 {"Noise",4,3,5,2,2,31,72,65,64,73,2790,34,0,1.5f,4.8f,70},
 {"Brazilian Funk",4,0,3,0,1,76,92,38,46,34,1680,12,0,1.5f,1.4f,16},
 {"Digicore",2,2,3,2,2,49,73,39,81,49,5760,21,0,1,0,44},
 {"Cloud Rap",0,0,1,1,0,13,86,5,20,87,830,3,117,1,0,53},
 // Pop
 {"Pop",1,2,1,0,0,42,64,12,49,54,1630,14,0,1,0,46},
 {"Disco",1,4,2,0,0,65,50,9,57,34,1340,27,0,1,0,29},
 {"Bedroom Pop",1,0,0,2,0,32,43,6,43,54,1750,7,0,1,0,35},
 {"Synth Pop",1,2,3,1,0,45,62,17,60,61,2230,26,64,1,0,59},
 {"Electropop",2,2,4,0,1,52,71,29,71,48,3820,19,0,1,0,38},
 {"Bubblegum Pop",3,0,2,0,0,57,60,8,68,32,4360,13,0,3,3.7f,19},
 {"K-Pop",4,2,1,1,1,63,77,34,61,50,3280,19,57,2,2.9f,44},
 {"City Pop",1,0,0,0,0,53,54,5,54,49,2340,9,0,1,0,39},
 {"Reggaeton",0,0,1,0,0,49,92,13,35,40,1280,9,0,1,0,37},
 {"Dancehall",1,4,0,1,0,35,88,10,41,65,1070,21,69,1,0,56},
 // Electronic expansion
 {"Hardstyle",4,2,3,0,1,92,94,88,66,52,2780,22,0,2,4.8f,39},
 {"Trance",4,2,2,0,0,61,69,16,62,37,2410,20,0,1,0,31},
 {"Space Bass",2,2,3,1,2,35,78,42,72,66,3230,35,74,1,0,59},
 {"Ambient",1,1,0,2,0,5,57,2,29,89,1120,8,0,1,0,79},
 {"Industrial",4,2,5,1,3,67,82,69,61,61,2860,40,83,2,4.2f,61},
 {"Chiptune",1,3,4,0,1,44,63,12,62,43,3410,8,0,1,0,46},
 {"Jersey Club",0,0,1,0,1,81,90,22,45,25,1830,6,0,1,0,11},
 {"Latin Pop",3,0,1,1,0,49,70,7,44,48,2010,13,37,2,2.9f,43},
 {"Country Pop",1,0,0,0,0,35,49,2,38,58,1390,7,0,1,0,31},
 {"Dubstep",2,2,3,1,2,49,84,59,72,68,3200,42,53,1,0,64},
 {"Future Bass",4,2,2,2,0,24,67,13,62,73,3270,20,0,1,0,65},
 {"Midtempo Bass",4,2,3,1,2,49,79,62,56,71,1730,37,91,1,0,69},
 {"Gabber",4,2,3,0,1,97,95,93,75,40,3970,19,0,2,4.7f,26},
 {"Speed House",2,2,4,0,1,63,75,28,63,31,2440,28,0,1,0,33},
 {"Eurobeat",1,2,4,0,0,61,62,14,71,32,2640,25,0,1,0,30},
 {"Lofi Sub",0,0,0,0,0,0,0,0,0,63,1200,0,0,1,0,85},
 {"Lofi Bass Guitar",1,0,0,0,0,0,0,0,35,48,1160,6,0,1,0,34},
};
inline constexpr int initProgram = int(std::size(patches));
inline constexpr int presetCount = initProgram+1;
inline String presetName(int number)
{
    return number==initProgram ? "Init" : patches[number].name;
}
inline Params preset(int number)
{
    Params v {};
    for (size_t i = 0; i < v.size(); ++i) v[i] = specs[i].initial;
    if (number==initProgram)
    {
        v[knock]=0;
        v[weight]=0;
        v[tone]=0;
        v[length]=0;
        v[pitch]=0;
        v[transient]=0;
        return v;
    }
    const auto& patch = patches[number];
    v[engine]=float(patch.source); v[shape]=float(patch.oscillator); v[shape2]=float(patch.second);
    v[mode]=float(patch.voice); v[driveMode]=float(patch.distortion); v[knock]=patch.hit;
    v[weight]=patch.bass; v[destroy]=patch.dirt; v[tone]=patch.bright; v[length]=patch.tail;
    v[cutoff]=patch.filter; v[resonance]=patch.res; v[glide]=patch.drift;
    v[ratio]=patch.fmRatio; v[index]=patch.fmIndex; v[sustain]=patch.sustainLevel;
    // Keep heavily driven patches anchored with a clean fundamental and leave softer
    // patches headroom for their oscillator and ambience tails.
    v[sub]=patch.bass>=80 ? 66.f : patch.bass>=60 ? 56.f : 43.f;
    v[output]=patch.dirt>=55 ? -2.5f : -1.f;
    switch (number)
    {
        case 0: v[pitch]=27; v[pitchDecay]=25; v[transient]=34; v[decay]=880; break;
        case 1: v[pitch]=20; v[pitchDecay]=19; v[decay]=1160; v[release]=185; break;
        case 2: v[pitch]=9; v[transient]=4; v[attack]=8; v[release]=212; v[decay]=1110; break;
        case 3: v[layer1]=72; v[layer2]=43; v[layer3]=61; v[layer4]=0; v[comp]=28; break;
        case 4: v[width]=27; v[balance]=34; v[detune]=0; v[filterEnv]=48; break;
        case 5: v[balance]=38; v[detune]=4; v[filterEnv]=34; break;
        case 6: v[decay]=330; v[release]=95; v[detune]=0; v[filterEnv]=48; break;
        case 7: v[decay]=430; v[release]=66; v[balance]=22; v[comp]=19; break;
        case 8: v[decay]=260; v[release]=56; v[filterEnv]=88; v[balance]=18; v[detune]=0; break;
        case 9: v[table]=82; v[warp]=40; v[decay]=365; v[filterEnv]=59; break;
        case 10: v[layer1]=83; v[layer2]=0; v[layer3]=0; v[layer4]=18;
                 v[modDecay]=42; v[pitch]=10; v[pitchDecay]=28; v[filterEnv]=16; v[transient]=5;
                 v[decay]=510; v[release]=145; v[oneShot]=1; break;
        case 11: v[modDecay]=168; v[pitch]=9; v[pitchDecay]=16; v[decay]=410; v[release]=105; break;
        case 12: v[layer1]=0; v[layer2]=100; v[layer3]=24; v[layer4]=0; v[balance]=53;
                 v[detune]=28; v[phase]=14; v[table]=69; v[attack]=22; break;
        case 13: v[table]=73; v[warp]=49; v[lfoDepth]=71; v[lfoDest]=1; v[lfoRate]=2.6f; break;
        case 14: v[layer1]=32; v[layer2]=46; v[layer3]=74; v[layer4]=23; v[algorithm]=2;
                 v[table]=86; v[warp]=42; v[crush]=22; break;
        case 15: v[attack]=19; v[release]=260; v[balance]=34; v[detune]=0; break;
        case 16: v[layer1]=91; v[layer2]=26; v[layer3]=23; v[layer4]=0;
                 v[tableChoice]=3; v[pitch]=24; v[decay]=980; v[comp]=25; v[clip]=24; break;
        case 17: v[pitch]=31; v[pitchDecay]=23; v[transient]=30; v[decay]=670; v[clip]=28; break;
        case 18: v[layer1]=63; v[layer2]=56; v[layer3]=13; v[layer4]=0;
                 v[balance]=24; v[pitch]=26; v[comp]=38; break;
        case 19: v[pitch]=18; v[pitchDecay]=11; v[decay]=315; v[release]=58; v[clip]=18; break;
        case 20: v[layer1]=0; v[layer2]=71; v[layer3]=24; v[layer4]=0;
                 v[balance]=30; v[crush]=45; v[lfoDest]=0; v[lfoDepth]=29; break;
        case 21: v[layer1]=91; v[layer2]=21; v[layer3]=0; v[layer4]=19;
                 v[pitch]=27; v[pitchDecay]=17; v[transient]=20; v[decay]=290; v[release]=75; v[comp]=17; break;
        case 22: v[table]=87; v[warp]=47; v[crush]=31; v[decay]=445; break;
        case 23: v[pitch]=7; v[transient]=2; v[attack]=26; v[release]=390; break;
        case 24: v[balance]=44; v[decay]=470; v[filterEnv]=39; break;
        case 25: v[width]=28; v[detune]=0; v[decay]=290; v[filterEnv]=60; break;
        case 26: v[stringVoice]=2; v[attack]=6; v[decay]=470; v[release]=174;
                 v[sub]=21; v[filterEnv]=23; v[chorus]=13; v[reverb]=16; break;
        case 27: v[balance]=43; v[detune]=18; v[filterEnv]=39; v[release]=190; break;
        case 28: v[table]=76; v[warp]=23; v[decay]=340; v[comp]=23; break;
        case 29: v[modDecay]=76; v[decay]=235; v[pitch]=6; v[release]=82; break;
        case 30: v[layer1]=58; v[layer2]=59; v[layer3]=36; v[layer4]=0; v[comp]=32; break;
        case 31: v[stringVoice]=1; v[decay]=380; v[release]=105; v[sub]=29; v[filterEnv]=31; break;
        case 32: v[pitch]=14; v[pitchDecay]=24; v[decay]=425; v[release]=95; break;
        case 33: v[width]=35; v[balance]=39; v[detune]=0; v[filterEnv]=27; break;
        case 34: v[layer1]=83; v[layer2]=47; v[layer3]=28; v[layer4]=0;
                 v[pitch]=40; v[pitchDecay]=34; v[decay]=475; v[clip]=40; break;
        case 35: v[layer1]=0; v[layer2]=80; v[layer3]=54; v[layer4]=0;
                 v[detune]=22; v[balance]=47; v[decay]=270; v[release]=75; break;
        case 36: v[table]=71; v[warp]=69; v[lfoDest]=1; v[lfoDepth]=58; v[lfoRate]=1.7f; break;
        case 37: v[attack]=260; v[release]=880; v[balance]=32; v[detune]=0; break;
        case 38: v[layer1]=31; v[layer2]=64; v[layer3]=53; v[layer4]=0;
                 v[balance]=24; v[crush]=28; v[lfoDest]=0; v[lfoDepth]=34; v[lfoRate]=3.1f; break;
        case 39: v[width]=23; v[detune]=0; v[balance]=29; v[crush]=51; v[decay]=340; break;
        case 40: v[pitch]=29; v[pitchDecay]=22; v[decay]=255; v[release]=68; v[transient]=22; break;
        case 41: v[modDecay]=115; v[pitch]=3; v[decay]=400; v[release]=110; break;
        case 42: v[stringVoice]=2; v[decay]=520; v[release]=165; v[sub]=24; v[filterEnv]=18; break;
        case 43: v[table]=75; v[warp]=64; v[lfoDepth]=75; v[lfoDest]=1; v[lfoRate]=4.1f; break;
        case 44: v[layer1]=19; v[layer2]=83; v[layer3]=51; v[layer4]=0;
                 v[detune]=24; v[attack]=42; v[release]=255; v[balance]=56; break;
        case 45: v[layer1]=49; v[layer2]=79; v[layer3]=56; v[layer4]=0;
                 v[warp]=30; v[lfoDepth]=34; v[lfoDest]=0; v[lfoRate]=2.1f; v[comp]=38; break;
        case 46: v[layer1]=95; v[layer2]=44; v[layer3]=19; v[layer4]=0;
                 v[pitch]=43; v[pitchDecay]=23; v[decay]=355; v[clip]=55; break;
        case 47: v[table]=72; v[warp]=28; v[decay]=235; v[release]=64; v[filterEnv]=57; break;
        case 48: v[width]=34; v[balance]=36; v[detune]=6; v[decay]=250; v[release]=62; v[filterEnv]=51; break;
        case 49: v[attack]=12; v[decay]=750; v[release]=145; v[sub]=0;
                 v[transient]=0; v[filterType]=0; break;
        case 50: v[stringVoice]=1; v[attack]=6; v[decay]=290; v[release]=105;
                 v[sub]=0; v[transient]=0; v[filterEnv]=19; break;
        default: break;
    }
    // Put movement and space only on patches with a reason to use them.
    switch (number)
    {
        case 3: v[tableChoice]=3; break;
        case 5: v[chorus]=11; break;
        case 9: v[tableChoice]=1; break;
        case 12: v[chorus]=19; v[tableChoice]=1; v[detuneA]=5; break;
        case 13: v[tableChoice]=3; v[flanger]=12; break;
        case 14: v[tableChoice]=2; v[delay]=14; break;
        case 15: v[chorus]=9; break;
        case 20: v[tableChoice]=3; v[flanger]=23; break;
        case 22: v[tableChoice]=2; v[delay]=10; break;
        case 23: v[reverb]=11; break;
        case 25: v[chorus]=9; break;
        case 27: v[chorus]=26; v[detuneA]=3; break;
        case 28: v[tableChoice]=2; break;
        case 30: v[tableChoice]=1; break;
        case 31: v[chorus]=8; break;
        case 35: v[tableChoice]=1; v[chorus]=16; v[delay]=11; break;
        case 36: v[tableChoice]=2; v[delay]=19; v[reverb]=14; break;
        case 37: v[reverb]=33; v[delay]=19; break;
        case 38: v[tableChoice]=3; v[flanger]=16; break;
        case 43: v[tableChoice]=3; break;
        case 44: v[tableChoice]=2; v[chorus]=22; v[reverb]=12; break;
        case 45: v[tableChoice]=3; break;
        case 47: v[tableChoice]=1; break;
        default: break;
    }
    v[phaseB]=v[phase];
    v[widthB]=v[width];
    for (size_t i=0; i<v.size(); ++i) v[i] = jlimit(specs[i].lo,specs[i].hi,v[i]);
    return v;
}
}
