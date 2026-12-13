#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "TapeLookAndFeel.h"

namespace mtp
{
    // Pokrętło 3D ze skalą, czerwonym znacznikiem kalibracji i blokadą (CAL)
    class TapeKnob : public juce::Component
    {
    public:
        struct Config
        {
            float baseSize  = 110.0f;   // bok komponentu w układzie bazowym
            float knobR     = 26.0f;
            float tickR     = 33.0f;
            float labelR    = 46.0f;
            int   ticks     = 11;       // liczba kresek (0 = brak)
            std::vector<std::pair<float, juce::String>> labels;   // pozycja 0..1 -> tekst
            float calPos    = -1.0f;    // pozycja czerwonego znacznika (0..1), -1 = brak
            float startAngle = juce::MathConstants<float>::pi * 1.25f;
            float endAngle   = juce::MathConstants<float>::pi * 2.75f;
            bool  chicken   = false;    // przełącznik obrotowy
            bool  lamps     = false;    // lampki przy opisach (przełącznik)
            float labelFont = 11.0f;
            juce::String title;         // podpis pod pokrętłem
        };

        explicit TapeKnob (Config c);

        void setLocked (bool shouldLock, float lockedNormalisedPos);
        bool isLocked() const noexcept { return locked; }

        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        void resized() override;

        juce::Slider slider;

    private:
        juce::Point<float> centre() const { return getLocalBounds().toFloat().getCentre(); }
        float k() const { return (float) getWidth() / cfg.baseSize; }
        float currentNormalised() const;

        Config cfg;
        bool locked = false;
    };

    // Przełącznik dźwigniowy poziomy (METER IN/OUT, UNCAL OFF/ON)
    class BatToggle : public juce::Button
    {
    public:
        BatToggle (const juce::String& title, const juce::String& leftText, const juce::String& rightText);
        void paintButton (juce::Graphics&, bool over, bool down) override;
    private:
        juce::String left, right;
    };

    // Kremowy przycisk 3D z zieloną diodą (jak w magnetofonie)
    class CreamButton : public juce::Button
    {
    public:
        explicit CreamButton (const juce::String& label, bool amberLamp = false);
        void paintButton (juce::Graphics&, bool over, bool down) override;
    private:
        bool amber;
    };

    // Kołyskowy włącznik zasilania
    class PowerRocker : public juce::Button
    {
    public:
        PowerRocker();
        void paintButton (juce::Graphics&, bool over, bool down) override;
    };

    // Wyświetlacz TAPE / CAL / HEAD - żółte podświetlane pola
    class GridDisplay : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        GridDisplay();
        void setSelection (int tape, int cal, int head);
        std::function<void (int column, int value)> onSelect;

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;

    private:
        juce::Rectangle<float> cell (int col, int row) const;
        bool cellToValue (int col, int row, int& value) const;
        int sel[3] { 1, 1, 1 };
        int hoverCol = -1, hoverRow = -1;
    };

    // Miernik VU z żółtym podświetleniem
    class VUMeter : public juce::Component
    {
    public:
        void setLevel (float meanSquare, float peak);
        void paint (juce::Graphics&) override;
    private:
        float vu = 0.0f;       // amplituda względna (1 = 0 VU)
        float needle = 0.0f;   // wychylenie 0..1
        float velocity = 0.0f;
        int   peakHold = 0;
    };

    // Żółty wyświetlacz z nazwą taśmy
    class TapeDisplay : public juce::Component
    {
    public:
        void setText (const juce::String& line1, const juce::String& line2);
        void paint (juce::Graphics&) override;
    private:
        juce::String l1, l2;
    };

    // Lampki aktywnych głowic (SYNC / REPRO / INPUT)
    class HeadLamps : public juce::Component
    {
    public:
        void setState (bool input, bool sync, bool repro);
        void paint (juce::Graphics&) override;
    private:
        bool in = false, sy = false, re = true;
    };

    // Komunikat o zmianie taśmy
    class TapeToast : public juce::Component, private juce::Timer
    {
    public:
        TapeToast();
        void show (const juce::String& title, const juce::String& subtitle, juce::Colour accent);
        void paint (juce::Graphics&) override;
    private:
        void timerCallback() override;
        juce::String t1, t2;
        juce::Colour col;
        float alpha = 0.0f;
        int   ticks = 0;
    };

    class AIButton : public juce::Button
    {
    public:
        AIButton();
        void setProgress (float p, bool running, bool thinking);
        void paintButton (juce::Graphics&, bool over, bool down) override;
    private:
        float progress = 0.0f, pulse = 0.0f;
        bool running = false, thinking = false;
    };

    class InfoPanel : public juce::Component
    {
    public:
        void setText (const juce::String& t) { text = t; repaint(); }
        void paint (juce::Graphics&) override;
    private:
        juce::String text;
    };
}
