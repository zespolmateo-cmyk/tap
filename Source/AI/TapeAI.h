#pragma once

#include "AIAnalyzer.h"
#include "Common/Params.h"

namespace mtp
{
    // AI TAPE ASSIST: dopasowuje taśmę, prędkość, emfazę, bias i wysterowanie do materiału.
    // Barwa: porównanie widma z profilem docelowym. Wysterowanie: symulacja magnetofonu na nagranym fragmencie.
    class TapeAI
    {
    public:
        enum Target { leadVocal = 0, backingVocals, vocalBus, drums, bass, instruments, mixBus, mastering, numTargets };
        enum Character { clean = 0, warm, saturated, lofi, numCharacters };

        static juce::StringArray targetNames();
        static juce::StringArray characterNames();

        struct Suggestion
        {
            TapeSettings settings;
            juce::String name;
            juce::String explanation;
            float saturationDb = 0.0f;
        };

        static Suggestion suggest (const AnalysisResult& r, int target, int character);

        // kompresja taśmy (dB) na głośnych fragmentach dla danych ustawień - używane też w testach
        static float measureSaturation (const AnalysisResult& r, const TapeSettings& s, float recordKnob);
    };
}
