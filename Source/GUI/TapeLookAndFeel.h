#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mtp
{
    struct Palette
    {
        static inline const juce::Colour red        { 0xffd8262f };
        static inline const juce::Colour redLight   { 0xffff6a6f };
        static inline const juce::Colour redDeep    { 0xff8e1118 };
        static inline const juce::Colour redGlow    { 0xffff3b44 };
        static inline const juce::Colour ink        { 0xff1b1013 };
        static inline const juce::Colour graphite   { 0xff171315 };
        static inline const juce::Colour graphite2  { 0xff2a2326 };
        static inline const juce::Colour textLight  { 0xffeee6e6 };
        static inline const juce::Colour textDim    { 0xffa89a9b };
        static inline const juce::Colour amber      { 0xffffb63d };
        static inline const juce::Colour amberDim   { 0xff6d6150 };
        static inline const juce::Colour cream      { 0xffe8e2d4 };
        static inline const juce::Colour creamDark  { 0xffb9b2a2 };
        static inline const juce::Colour ledGreen   { 0xff5dff6e };
    };

    juce::Font mateoFont (float height, bool bold = false);

    // metal szczotkowany (cieniowanie kątowe)
    void fillAngularMetal (juce::Graphics& g, juce::Point<float> c, float r, float base, float amp, juce::Colour tint = juce::Colours::white);

    // Czarne pokrętło 3D z białym wskaźnikiem (jak w magnetofonach studyjnych)
    void drawBlackKnob (juce::Graphics& g, juce::Point<float> centre, float radius, float angle, bool highlighted, bool locked = false);

    // Przełącznik obrotowy "chicken head"
    void drawChickenHead (juce::Graphics& g, juce::Point<float> centre, float radius, float angle, bool highlighted);

    // Okrągłe logo "M"
    void drawMLogo (juce::Graphics& g, juce::Rectangle<float> area);

    void drawScrew (juce::Graphics& g, juce::Point<float> centre, float radius, float angle);

    class TapeLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        TapeLookAndFeel();

        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                               float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

        void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        juce::Font getPopupMenuFont() override;

        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                                   bool isMouseOverButton, bool isButtonDown) override;
        juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

        void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip,
                         const juce::Rectangle<float>& body) override;
        juce::Font getSliderPopupFont (juce::Slider&) override;
        int getSliderPopupPlacement (juce::Slider&) override;

        void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
        juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                               juce::Rectangle<int> parentArea) override;
    };
}
