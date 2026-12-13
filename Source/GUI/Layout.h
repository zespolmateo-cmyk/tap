#pragma once

#include <juce_graphics/juce_graphics.h>

// Układ interfejsu w współrzędnych bazowych 1200 x 1040 (skalowany do rozmiaru okna)
namespace mtp::layout
{
    using R = juce::Rectangle<float>;
    using P = juce::Point<float>;

    constexpr float W = 1200.0f, H = 1040.0f, wood = 24.0f;

    inline R header()  { return { 24.0f, 24.0f, 1152.0f, 56.0f }; }
    inline R bridge()  { return { 24.0f, 80.0f, 1152.0f, 236.0f }; }
    inline R deck()    { return { 24.0f, 316.0f, 1152.0f, 596.0f }; }
    inline R aiStrip() { return { 24.0f, 912.0f, 1152.0f, 104.0f }; }

    // moduły kanałów na mostku mierników
    inline R module (int ch) { return { ch == 0 ? 36.0f : 606.0f, 92.0f, 558.0f, 212.0f }; }
    inline P inModule (int ch, float x, float y) { auto m = module (ch); return { m.getX() + x, m.getY() + y }; }

    inline R vuBezel (int ch) { auto m = module (ch); return { m.getX() + 12.0f, m.getY() + 12.0f, 232.0f, 140.0f }; }
    inline R vuLabel (int ch) { auto m = module (ch); return { m.getX() + 12.0f, m.getY() + 158.0f, 232.0f, 22.0f }; }

    inline P recCentre (int ch)    { return inModule (ch, 320.0f, 90.0f); }
    inline P repCentre (int ch)    { return inModule (ch, 420.0f, 90.0f); }
    inline P monCentre (int ch)    { return inModule (ch, 500.0f, 96.0f); }
    inline P meterCentre (int ch)  { return inModule (ch, 316.0f, 180.0f); }
    inline P uncalCentre (int ch)  { return inModule (ch, 420.0f, 180.0f); }
    inline P biasCentre (int ch)   { return inModule (ch, 508.0f, 182.0f); }

    // pokład
    constexpr float reelR = 200.0f;
    inline P reelCentre (int side) { return { side == 0 ? 276.0f : 924.0f, 452.0f }; }
    constexpr float packL = 152.0f, packR = 118.0f;

    inline P guideCentre (int side) { return { side == 0 ? 372.0f : 828.0f, 692.0f }; }
    constexpr float guideR = 24.0f;

    inline R transportPlate() { return { 400.0f, 652.0f, 400.0f, 60.0f }; }
    inline R powerRocker()    { return { 412.0f, 658.0f, 38.0f, 48.0f }; }
    inline P powerLed()       { return { 512.0f, 682.0f }; }
    inline R tapeDisplay()    { return { 524.0f, 664.0f, 164.0f, 36.0f }; }
    inline P speedCentre()    { return { 730.0f, 682.0f }; }
    inline P wearCentre()     { return { 776.0f, 678.0f }; }

    inline R headLamps()      { return { 496.0f, 748.0f, 208.0f, 22.0f }; }
    inline float headX (int i) { return 528.0f + (float) i * 72.0f; }

    inline R leftPanel()  { return { 40.0f, 664.0f, 300.0f, 236.0f }; }
    inline R rightPanel() { return { 860.0f, 664.0f, 300.0f, 236.0f }; }
    inline R toast()      { return { 380.0f, 566.0f, 440.0f, 66.0f }; }

    // lewy panel: rzędy przycisków (y względem panelu), kolumny cx
    constexpr float lpRowY[] = { 44.0f, 120.0f, 178.0f };
    constexpr float lpColX[] = { 80.0f, 220.0f };
    constexpr float lpRowH = 54.0f;

    // prawy panel: siatka i przyciski cyklu
    inline R gridArea() { auto p = rightPanel(); return { p.getX() + 10.0f, p.getY() + 26.0f, 280.0f, 150.0f }; }
    constexpr float gridColX[] = { 0.0f, 126.0f, 202.0f };
    constexpr float gridColW[] = { 120.0f, 70.0f, 78.0f };
}
