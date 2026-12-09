#pragma once
#include <array>
#include <string>

struct SynthPreset
{
    const char* name;
    const char* category;
    int bank; // 0 = Perreo 2K, 1 = Hybrid X
    int engine;
    float cutoff;
    float resonance;
    float filterEnv;
    float detune;
    float punch;
    float drive;
    float attack;
    float decay;
    float sustain;
    float release;
    float delay;
    float reverb;
    float glide;
    bool mono;
};

inline const std::array<SynthPreset, 32>& getFactoryPresets()
{
    static const std::array<SynthPreset, 32> presets = {{
        // Bank 0: Perreo 2K
        { "Marquesina Saw",   "Lead",    0, 0, 11000.f, 22.f, 42.f, 52.f, 18.f, 18.f,   4.f,  380.f, 78.f,  240.f, 24.f, 28.f,   0.f, false },
        { "Callejon Pizz",    "Pluck",   0, 1,  1400.f, 28.f, 78.f, 28.f, 40.f, 12.f,   0.f,  180.f,  0.f,  150.f, 30.f, 26.f,   0.f, false },
        { "Bling Brass Hit",  "Brass",   0, 2,  1100.f, 34.f, 85.f, 42.f, 32.f, 26.f,   8.f,  290.f, 45.f,  170.f, 14.f, 24.f,   0.f, false },
        { "Luna FM Marimba",  "Bell",    0, 3,  8800.f, 12.f, 36.f, 22.f, 25.f,  6.f,   0.f,  420.f,  8.f,  340.f, 34.f, 38.f,   0.f, false },
        { "808 Perreo Sub",   "Bass",    0, 4,   420.f, 18.f, 35.f, 12.f, 76.f, 34.f,   2.f,  480.f, 62.f,  180.f,  0.f,  0.f,  45.f, true  },
        { "Drama Strings 04", "Strings", 0, 5,  5600.f, 14.f, 20.f, 60.f,  0.f,  8.f, 180.f,  750.f, 88.f,  620.f, 18.f, 48.f,   0.f, false },
        { "Silbido Nocturno", "Lead",    0, 6,  9200.f, 15.f, 18.f, 18.f,  8.f, 10.f,  18.f,  300.f, 92.f,  210.f, 32.f, 35.f,  95.f, true  },
        { "Organo Caliente",  "Pluck",   0, 7,  6800.f, 16.f, 28.f, 24.f, 28.f, 22.f,   2.f,  240.f, 72.f,  110.f, 20.f, 22.f,   0.f, false },
        { "Anthem Club Saw",  "Lead",    0, 0,  6200.f, 30.f, 64.f, 68.f, 22.f, 24.f,  12.f,  440.f, 74.f,  320.f, 28.f, 36.f,   0.f, false },
        { "Staccato Cristal", "Pluck",   0, 1,  2200.f, 32.f, 82.f, 40.f, 52.f, 16.f,   0.f,  135.f,  0.f,  110.f, 36.f, 30.f,   0.f, false },
        { "Mambo Brass 2K",   "Brass",   0, 2,  1600.f, 26.f, 72.f, 35.f, 38.f, 30.f,   4.f,  210.f, 30.f,  130.f, 16.f, 20.f,   0.f, false },
        { "Bell Tropikal",    "Bell",    0, 3, 12000.f, 10.f, 48.f, 30.f, 16.f,  8.f,   0.f,  640.f, 15.f,  520.f, 38.f, 45.f,   0.f, false },
        { "Bajo Caserio",     "Bass",    0, 4,   950.f, 38.f, 68.f, 46.f, 45.f, 42.f,   2.f,  260.f, 55.f,  120.f,  0.f,  4.f,  35.f, true  },
        { "Cuerdas 2006",     "Strings", 0, 5,  4400.f, 10.f, 16.f, 54.f,  0.f,  6.f, 260.f,  900.f, 90.f,  780.f, 22.f, 54.f,   0.f, false },
        { "Silbido G-Lead",   "Lead",    0, 6, 11500.f, 12.f, 12.f, 14.f, 14.f, 14.f,  10.f,  250.f, 95.f,  180.f, 28.f, 30.f, 125.f, true  },
        { "Organo Dembow",    "Pluck",   0, 7,  5200.f, 22.f, 42.f, 32.f, 36.f, 28.f,   0.f,  165.f, 40.f,   95.f, 24.f, 18.f,   0.f, false },

        // Bank 1: Hybrid X
        { "Cine Warm Pad",    "Pad",     1, 8,  2600.f, 24.f, 34.f, 58.f,  0.f, 14.f, 340.f, 1200.f, 86.f,  950.f, 26.f, 56.f,   0.f, false },
        { "Glass Choir X",    "Pad",     1, 8,  5400.f, 16.f, 28.f, 48.f,  0.f,  8.f, 420.f, 1400.f, 82.f, 1150.f, 34.f, 64.f,   0.f, false },
        { "Bi-Timbral Brass", "Brass",   1, 9,  1250.f, 30.f, 74.f, 44.f, 14.f, 22.f,  36.f,  520.f, 68.f,  290.f, 18.f, 34.f,   0.f, false },
        { "Analog Drift",     "Lead",    1, 9,  3800.f, 28.f, 52.f, 36.f, 18.f, 26.f,  12.f,  440.f, 82.f,  240.f, 30.f, 32.f,  65.f, true  },
        { "Velvet Sub Layer", "Bass",    1, 9,   680.f, 26.f, 48.f, 22.f, 46.f, 32.f,   4.f,  380.f, 64.f,  160.f,  0.f,  6.f,  40.f, true  },
        { "Evolving Shimmer", "Pad",     1, 8,  7200.f, 20.f, 42.f, 66.f,  0.f, 10.f, 290.f, 1500.f, 80.f, 1200.f, 42.f, 68.f,   0.f, false },
        { "Tape Pluck X",     "Pluck",   1, 9,  1350.f, 24.f, 76.f, 30.f, 34.f, 18.f,   0.f,  240.f,  8.f,  210.f, 32.f, 34.f,   0.f, false },
        { "Dark Horizon Pad", "Pad",     1, 8,  1450.f, 36.f, 40.f, 54.f,  0.f, 24.f, 480.f, 1600.f, 84.f, 1100.f, 24.f, 52.f,   0.f, false },
        { "Formant Keys",     "Pluck",   1, 9,  2400.f, 42.f, 64.f, 26.f, 20.f, 16.f,   2.f,  360.f, 28.f,  260.f, 28.f, 36.f,   0.f, false },
        { "Solstice Strings", "Strings", 1, 5,  4800.f, 16.f, 24.f, 64.f,  0.f, 12.f, 320.f, 1100.f, 90.f,  880.f, 22.f, 58.f,   0.f, false },
        { "Crystal Harp X",   "Bell",    1, 3, 11000.f, 14.f, 54.f, 34.f, 14.f,  6.f,   0.f,  780.f, 12.f,  640.f, 40.f, 54.f,   0.f, false },
        { "Brassy Poly X",    "Brass",   1, 2,  1400.f, 28.f, 78.f, 48.f, 24.f, 24.f,  22.f,  410.f, 54.f,  230.f, 16.f, 30.f,   0.f, false },
        { "Deep Bi-Bass",     "Bass",    1, 4,   820.f, 34.f, 62.f, 38.f, 52.f, 36.f,   2.f,  320.f, 58.f,  140.f,  0.f,  6.f,  30.f, true  },
        { "Nebula Vox Pad",   "Pad",     1, 8,  3600.f, 26.f, 32.f, 62.f,  0.f, 12.f, 560.f, 1800.f, 88.f, 1400.f, 36.f, 66.f,   0.f, false },
        { "Sync Bite Lead",   "Lead",    1, 9,  2900.f, 44.f, 82.f, 40.f, 28.f, 30.f,   4.f,  320.f, 70.f,  190.f, 26.f, 28.f,  55.f, true  },
        { "Twilight Organ",   "Pluck",   1, 7,  4200.f, 18.f, 30.f, 28.f, 16.f, 18.f,   8.f,  480.f, 76.f,  340.f, 28.f, 44.f,   0.f, false }
    }};
    return presets;
}
