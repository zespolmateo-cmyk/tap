#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mtp
{
    // Szpula z taśmą (kolor wg rodzaju taśmy, logo M, nazwa taśmy) - obraca się podczas odtwarzania
    class ReelView : public juce::Component
    {
    public:
        explicit ReelView (int side);

        void setTape (int tapeIndex);
        void advance (float radians);          // obrót (ujemny = przeciwnie do wskazówek zegara)
        float getPackRadius() const;           // promień nawoju w układzie bazowym

        // obszar komponentu w układzie bazowym
        juce::Rectangle<float> baseBounds() const;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        void render();
        juce::Point<float> localCentre() const;

        int side;
        int tape = 1;
        float angle = 0.0f;
        juce::Image reelImage;
    };
}
