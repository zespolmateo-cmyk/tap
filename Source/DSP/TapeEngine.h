#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>
#include "Biquad.h"
#include "Common/Params.h"

namespace mtp
{
    // Linia opóźniająca z interpolacją Hermite'a (przesuw taśmy, wow & flutter)
    struct DelayLine
    {
        std::vector<float> buf;
        int mask = 0, w = 0;

        void prepare (int minSize)
        {
            int n = 1;
            while (n < minSize) n <<= 1;
            buf.assign ((size_t) n, 0.0f);
            mask = n - 1;
            w = 0;
        }

        void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }

        inline void  push (float x) noexcept        { buf[(size_t) w] = x; w = (w + 1) & mask; }
        inline float tap (int d) const noexcept     { return buf[(size_t) ((w - 1 - d) & mask)]; }

        inline float read (double d) const noexcept
        {
            const int   i = (int) d;
            const float f = (float) (d - (double) i);
            const float ym1 = tap (i - 1), y0 = tap (i), y1 = tap (i + 1), y2 = tap (i + 2);
            const float c1 = 0.5f * (y1 - ym1);
            const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
            const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
            return ((c3 * f + c2) * f + c1) * f + y0;
        }
    };

    struct EngineChannel
    {
        int   monitor = monRepro;
        float recDb   = 0.0f;   // wzmocnienie zapisu (0 = kalibracja)
        float repDb   = 0.0f;   // wzmocnienie odczytu (0 = kalibracja)
        float bias    = 0.0f;   // -3 .. +3
    };

    struct EngineParams
    {
        EngineChannel ch[2];
        int   speed = ips30, tape = 1, cal = 1, head = head12, emph = emphNAB;
        bool  autoLevel = true, noise = false, power = true;
        float wear = 0.0f;
    };

    // Model dwukanałowego magnetofonu studyjnego.
    // Tor: zapis (emfaza, bias, nasycenie taśmy) -> przesuw taśmy (wow/flutter, zużycie)
    //      -> głowica SYNC lub REPRO (pasmo, head bump, szum, przesłuch) -> Auto-Level -> odczyt
    class TapeEngine
    {
    public:
        void prepare (double sampleRate, int numChannels);
        void reset();
        void process (float* const* data, int numChannels, int numSamples, const EngineParams& p) noexcept;

        double getBaseDelaySeconds() const noexcept { return kBaseDelay; }

        // wyłączenie wow/flutter i zaników (pomiary, symulacja AI)
        void setModulationEnabled (bool on) noexcept { modulationOn = on; }

        static constexpr double kBaseDelay = 0.003;   // 3 ms - stałe opóźnienie wszystkich trybów

    private:
        struct Channel
        {
            Biquad preHF, preLF, biasShelf, dcBlock, deHF, deLF;
            Biquad rHP, rBump, rDip, rLP, rToneLo, rToneHi, rWear;
            Biquad sHP, sBump, sLP1, sLP2, sWear;
            Biquad nHP, nShelf, xLP;
            DelayLine dry, tape;

            juce::SmoothedValue<float> recDb, repDb, wIn, wSync, wRepro;
            float  autoGain = 1.0f;
            double inPow = 0.0, outPow = 0.0;
            float  biasDrive = 1.0f, asym = 0.0f, asymOffset = 0.0f;
            juce::uint32 rng = 1;
        };

        struct FilterKey
        {
            int speed = -1, tape = -1, cal = -1, head = -1, emph = -1;
            float bias[2] { 99.0f, 99.0f };
            float wear = -1.0f;
            bool operator== (const FilterKey& o) const
            {
                return speed == o.speed && tape == o.tape && cal == o.cal && head == o.head && emph == o.emph
                    && juce::exactlyEqual (bias[0], o.bias[0]) && juce::exactlyEqual (bias[1], o.bias[1]) && juce::exactlyEqual (wear, o.wear);
            }
        };

        void updateFilters (const EngineParams& p);
        static inline float saturate (float v, float p) noexcept
        {
            return v / std::pow (1.0f + std::pow (std::abs (v), p), 1.0f / p);
        }
        static inline float randUniform (juce::uint32& s) noexcept
        {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            return (float) s * (2.0f / 4294967295.0f) - 1.0f;
        }

        double fs = 192000.0;
        int    channels = 2;
        Channel chan[2];
        FilterKey key;

        // parametry zależne od taśmy (liczone w updateFilters)
        float k0 = 1.0f, invK0 = 1.0f, softness = 2.2f;
        float noiseGain = 0.0f, xtalkSync = 0.06f, xtalkRepro = 0.005f;
        float wowDepth = 0.0f, flutterDepth = 0.0f, scrapeDepth = 0.0f, azimuthSamples = 0.0f;
        float dropRate = 0.0f;

        // wow & flutter (wspólne dla obu kanałów - jedna taśma)
        double phW1 = 0.0, phW2 = 0.3, phF1 = 0.1, phF2 = 0.7;
        float  scrape = 0.0f, scrapeLP = 0.0f, drift = 0.0f;
        juce::uint32 modRng = 12345;

        // zaniki (dropouts) przy zużytej taśmie
        int   dropPos = 0, dropLen = 0;
        float dropDepth = 0.0f;

        juce::SmoothedValue<float> powerS;
        int   baseDelaySamples = 0;
        bool  primed = false;
        bool  modulationOn = true;
    };
}
