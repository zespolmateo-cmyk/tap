#pragma once

#include <juce_core/juce_core.h>

// Wspólne stałe, parametry i struktury Mateo Tape Pro

#define PL(text) juce::String::fromUTF8 (text)

namespace mtp
{
    enum Monitor { monInput = 0, monSync = 1, monRepro = 2 };
    enum Speed   { ips15 = 0, ips30 = 1 };
    enum Emph    { emphNAB = 0, emphCCIR = 1 };
    enum Head    { head14 = 0, head12 = 1, head1 = 2 };

    // ---- rodzaje taśm Mateo ----------------------------------------------------
    struct TapeType
    {
        const char* code;        // krótka nazwa do wyświetlacza
        const char* name;        // pełna nazwa
        const char* description; // opis (UTF-8)
        float headroomDb;        // zapas do nasycenia nad 0 VU przy kalibracji +3
        float softness;          // kształt nasycenia (mniej = łagodniej, wcześniej)
        float asym;              // asymetria = parzyste harmoniczne
        float hissDb;            // szum względem 0 VU (15 IPS, 1/2", +3)
        float hfDb;              // charakter góry
        float lowDb;             // charakter dołu
        juce::uint32 reel;       // kolor szpuli
        juce::uint32 reelDark;
    };

    constexpr int kNumTapes = 6;

    inline const TapeType& tapeType (int i)
    {
        static const TapeType tapes[kNumTapes] = {
            { "M-1 VINTAGE", "MATEO M-1 VINTAGE", "ciepła, miękka, wcześnie się nasyca, więcej szumu",
              12.0f, 1.8f, 0.10f, -60.0f, -1.2f,  0.6f, 0xffc8834e, 0xff6e3b1c },
            { "M-2 STUDIO",  "MATEO M-2 STUDIO",  "klasyczna taśma studyjna, mocny środek i uderzenie",
              14.0f, 2.2f, 0.06f, -63.0f, -0.4f,  0.3f, 0xffd2d3d8, 0xff707278 },
            { "M-3 HOT",     "MATEO M-3 HOT",     "wysoki poziom wyjściowy, czysta i otwarta",
              16.5f, 2.6f, 0.04f, -65.0f,  0.2f,  0.0f, 0xff4f86d6, 0xff1d3f75 },
            { "M-4 MASTER",  "MATEO M-4 MASTER",  "największy zapas, najczystsza, do masteringu",
              18.0f, 3.0f, 0.02f, -68.0f,  0.4f,  0.2f, 0xffe9c35f, 0xff8a6a1c },
            { "M-5 RED",     "MATEO M-5 RED",     "agresywna, ziarnista, szybko się przesterowuje",
              10.0f, 1.5f, 0.03f, -58.0f,  0.6f, -0.4f, 0xffd8333d, 0xff6e0f16 },
            { "M-6 NOIR",    "MATEO M-6 NOIR",    "ciemna, gładka, gęsty dół, zaokrąglona góra",
              13.0f, 2.0f, 0.08f, -62.0f, -2.0f,  1.0f, 0xff3a3a3f, 0xff111113 },
        };
        return tapes[juce::jlimit (0, kNumTapes - 1, i)];
    }

    inline juce::StringArray tapeCodes()
    {
        juce::StringArray a;
        for (int i = 0; i < kNumTapes; ++i)
            a.add (tapeType (i).code);
        return a;
    }

    constexpr float kCalDb[] = { 0.0f, 3.0f, 4.5f, 6.0f };   // +3 / +6 / +7.5 / +9 względem +3

    inline juce::StringArray calNames()     { return { "+3", "+6", "+7.5", "+9" }; }
    inline juce::StringArray headNames()    { return { "1/4\"", "1/2\"", "1\"" }; }
    inline juce::StringArray speedNames()   { return { "15 IPS", "30 IPS" }; }
    inline juce::StringArray emphNames()    { return { "NAB", "CCIR" }; }
    inline juce::StringArray monitorNames() { return { "INPUT", "SYNC", "REPRO" }; }

    // pokrętła 0..10, pozycje kalibracji jak w oryginale (czerwone znaczniki)
    constexpr float kRecCal = 6.0f;
    constexpr float kRepCal = 8.0f;
    inline float recKnobToDb (float k) { return (k - kRecCal) * 3.0f; }   // -18 .. +12 dB
    inline float repKnobToDb (float k) { return (k - kRepCal) * 3.0f; }   // -24 .. +6 dB

    // ---- identyfikatory parametrów --------------------------------------------------
    namespace ID
    {
        inline constexpr const char* monitor = "mon";
        inline constexpr const char* uncal   = "uncal";
        inline constexpr const char* record  = "rec";
        inline constexpr const char* repro   = "rep";
        inline constexpr const char* bias    = "bias";
        inline constexpr const char* meter   = "meter";

        inline constexpr const char* speed     = "speed";
        inline constexpr const char* tape      = "tape";
        inline constexpr const char* cal       = "cal";
        inline constexpr const char* head      = "head";
        inline constexpr const char* emph      = "emph";
        inline constexpr const char* link      = "link";
        inline constexpr const char* autoLevel = "autolevel";
        inline constexpr const char* noise     = "noise";
        inline constexpr const char* wear      = "wear";
        inline constexpr const char* power     = "power";
    }

    inline juce::String chId (const char* base, int ch) { return juce::String (base) + (ch == 0 ? "_l" : "_r"); }

    // ---- komplet ustawień (preset) -------------------------------------------------
    struct ChannelSettings
    {
        int   monitor  = monRepro;
        bool  uncal    = false;
        float record   = kRecCal;
        float repro    = kRepCal;
        float bias     = 0.0f;     // -3 .. +3 (dodatni = over-bias, ciemniej)
        bool  meterOut = true;
    };

    struct TapeSettings
    {
        ChannelSettings ch[2];
        int   speed = ips30, tape = 1, cal = 1, head = head12, emph = emphNAB;
        bool  link = true, autoLevel = true, noise = false;
        float wear = 0.0f;   // 0 .. 10

        // szybkie tworzenie presetów (oba kanały jednakowo)
        static TapeSettings make (int tape, int speed, int cal, int head, int emph,
                                  bool uncal, float rec, float bias,
                                  int monitor = monRepro, bool noise = false, float wear = 0.0f)
        {
            TapeSettings s;
            s.tape = tape; s.speed = speed; s.cal = cal; s.head = head; s.emph = emph;
            s.noise = noise; s.wear = wear; s.link = true; s.autoLevel = true;
            for (auto& c : s.ch)
            {
                c.monitor = monitor; c.uncal = uncal; c.record = rec; c.bias = bias;
                c.repro = kRepCal; c.meterOut = true;
            }
            return s;
        }
    };
}
