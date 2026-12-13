#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mtp::DeckArt
{
    // Rysuje całe statyczne tło magnetofonu w układzie bazowym 1200 x 1040.
    // scale = rozmiar docelowy / rozmiar bazowy (tekstury liczone w tej rozdzielczości).
    void render (juce::Graphics& g, float scale);
}
