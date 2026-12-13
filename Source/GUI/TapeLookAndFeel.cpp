#include "TapeLookAndFeel.h"

namespace mtp
{
    using namespace juce;

    Font mateoFont (float height, bool bold)
    {
        return Font (FontOptions (height, bold ? Font::bold : Font::plain));
    }

    static Point<float> dirFromAngle (float a)  { return { std::sin (a), -std::cos (a) }; }

    // metal szczotkowany "kątowo" - jasność zależna od kąta, jak odbicie światła
    void fillAngularMetal (Graphics& g, Point<float> c, float r, float base, float amp, Colour tint)
    {
        constexpr int segments = 96;
        const float step = MathConstants<float>::twoPi / (float) segments;

        for (int i = 0; i < segments; ++i)
        {
            const float a = (float) i * step;
            const float mid = a + step * 0.5f;
            float b = base + amp * (0.60f * std::cos (2.0f * (mid - 0.65f))
                                  + 0.22f * std::cos (6.0f * mid + 1.1f)
                                  + 0.18f * std::cos (4.0f * (mid + 0.3f)));
            b = jlimit (0.0f, 1.0f, b);

            Path wedge;
            wedge.addPieSegment (c.x - r, c.y - r, 2.0f * r, 2.0f * r, a, a + step + 0.012f, 0.0f);
            g.setColour (Colour::fromFloatRGBA (b * tint.getFloatRed(), b * tint.getFloatGreen(),
                                                jmin (1.0f, (b * 1.015f + 0.005f) * tint.getFloatBlue()), 1.0f));
            g.fillPath (wedge);
        }
    }

    void drawBlackKnob (Graphics& g, Point<float> c, float R, float angle, bool highlighted, bool locked)
    {
        // cień
        for (int i = 0; i < 7; ++i)
        {
            const float k = 1.0f + (float) i * 0.045f;
            g.setColour (Colours::black.withAlpha (0.10f));
            g.fillEllipse (c.x - R * k + R * 0.08f, c.y - R * k + R * 0.22f, 2.0f * R * k, 2.0f * R * k);
        }

        if (highlighted && ! locked)
        {
            g.setColour (Palette::redGlow.withAlpha (0.35f));
            g.drawEllipse (c.x - R * 1.08f, c.y - R * 1.08f, R * 2.16f, R * 2.16f, R * 0.06f);
        }

        // spódnica z radełkowaniem
        fillAngularMetal (g, c, R, 0.16f, 0.09f);
        constexpr int teeth = 48;
        for (int i = 0; i < teeth; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / (float) teeth;
            const auto d = dirFromAngle (a);
            g.setColour ((i % 2) ? Colours::black.withAlpha (0.55f) : Colours::white.withAlpha (0.10f));
            g.drawLine ({ c + d * (R * 0.80f), c + d * (R * 0.985f) }, jmax (0.6f, R * 0.04f));
        }
        g.setColour (Colours::black);
        g.drawEllipse (c.x - R, c.y - R, 2.0f * R, 2.0f * R, jmax (0.8f, R * 0.035f));

        // korpus - czarny połysk
        const float rBody = R * 0.78f;
        {
            ColourGradient body (Colour (0xff4a4a50), c.x - rBody * 0.55f, c.y - rBody * 0.75f,
                                 Colour (0xff050506), c.x + rBody * 0.5f, c.y + rBody * 0.85f, true);
            g.setGradientFill (body);
            g.fillEllipse (c.x - rBody, c.y - rBody, 2.0f * rBody, 2.0f * rBody);
        }

        // chromowany pierścień i lekko wklęsła nakładka
        const float rRing = R * 0.66f;
        fillAngularMetal (g, c, rRing, 0.72f, 0.24f);
        const float rCap = R * 0.60f;
        fillAngularMetal (g, c, rCap, 0.13f, 0.07f);
        {
            ColourGradient cap (Colour (0x00000000), c.x, c.y - rCap, Colour (0x66000000), c.x, c.y + rCap, false);
            g.setGradientFill (cap);
            g.fillEllipse (c.x - rCap, c.y - rCap, 2.0f * rCap, 2.0f * rCap);
            ColourGradient spec (Colours::white.withAlpha (0.30f), c.x - rCap * 0.4f, c.y - rCap * 0.7f,
                                 Colours::white.withAlpha (0.0f), c.x - rCap * 0.1f, c.y + rCap * 0.1f, true);
            g.setGradientFill (spec);
            g.fillEllipse (c.x - rCap, c.y - rCap, 2.0f * rCap, 2.0f * rCap);
        }

        // połysk korpusu
        {
            Path arc;
            arc.addCentredArc (c.x, c.y, rBody * 0.9f, rBody * 0.9f, 0.0f, -2.3f, -0.6f, true);
            g.setColour (Colours::white.withAlpha (0.22f));
            g.strokePath (arc, PathStrokeType (R * 0.07f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        // biały wskaźnik
        const auto d = dirFromAngle (angle);
        const auto p1 = c + d * (R * 0.16f);
        const auto p2 = c + d * (R * 0.95f);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawLine ({ p1.translated (R * 0.03f, R * 0.05f), p2.translated (R * 0.03f, R * 0.05f) }, R * 0.10f);
        g.setColour (locked ? Colour (0xffd8d0c0) : Colour (0xfff7f4ee));
        g.drawLine ({ p1, p2 }, R * 0.085f);

        if (locked)
        {
            g.setColour (Colours::black.withAlpha (0.18f));
            g.fillEllipse (c.x - R, c.y - R, 2.0f * R, 2.0f * R);
        }
    }

    void drawChickenHead (Graphics& g, Point<float> c, float R, float angle, bool highlighted)
    {
        const auto d = dirFromAngle (angle);
        const Point<float> perp (-d.y, d.x);

        // korpus: tarcza + wydłużony wskaźnik
        Path shape;
        const float rb = R * 0.58f;
        shape.addEllipse (c.x - rb, c.y - rb, 2.0f * rb, 2.0f * rb);
        Path pointer;
        pointer.startNewSubPath (c + perp * (R * 0.42f) - d * (R * 0.45f));
        pointer.lineTo (c + d * (R * 0.98f) + perp * (R * 0.13f));
        pointer.quadraticTo (c + d * (R * 1.08f), c + d * (R * 0.98f) - perp * (R * 0.13f));
        pointer.lineTo (c - perp * (R * 0.42f) - d * (R * 0.45f));
        pointer.quadraticTo (c - d * (R * 0.75f), c + perp * (R * 0.42f) - d * (R * 0.45f));
        pointer.closeSubPath();
        shape.addPath (pointer);

        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillPath (shape, AffineTransform::translation (R * 0.08f, R * 0.18f));

        ColourGradient body (Colour (0xff4b4b52), c.x - R * 0.5f, c.y - R * 0.7f, Colour (0xff060607), c.x + R * 0.6f, c.y + R * 0.8f, false);
        g.setGradientFill (body);
        g.fillPath (shape);
        g.setColour (highlighted ? Palette::redGlow.withAlpha (0.8f) : Colours::black);
        g.strokePath (shape, PathStrokeType (jmax (0.8f, R * 0.04f)));

        // połysk
        ColourGradient spec (Colours::white.withAlpha (0.28f), c.x - R * 0.4f, c.y - R * 0.6f, Colours::white.withAlpha (0.0f), c.x, c.y + R * 0.2f, true);
        g.setGradientFill (spec);
        g.fillPath (shape);

        // biała linia na wskaźniku
        g.setColour (Colour (0xfff5f2ea));
        g.drawLine ({ c + d * (R * 0.15f), c + d * (R * 0.92f) }, R * 0.08f);

        // śrubka w środku
        const float rs = R * 0.14f;
        ColourGradient sc (Colour (0xffdddddd), c.x - rs, c.y - rs, Colour (0xff555555), c.x + rs, c.y + rs, false);
        g.setGradientFill (sc);
        g.fillEllipse (c.x - rs, c.y - rs, 2.0f * rs, 2.0f * rs);
    }

    void drawMLogo (Graphics& g, Rectangle<float> area)
    {
        auto r = area.withSizeKeepingCentre (jmin (area.getWidth(), area.getHeight()),
                                             jmin (area.getWidth(), area.getHeight()));
        const auto c = r.getCentre();
        const float R = r.getWidth() * 0.5f;

        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillEllipse (r.translated (0.0f, R * 0.08f));

        // srebrny pierścień
        fillAngularMetal (g, c, R, 0.70f, 0.25f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (r.reduced (0.5f), jmax (0.8f, R * 0.04f));

        // środek
        auto inner = r.reduced (R * 0.16f);
        ColourGradient bg (Colour (0xff3a0f14), c.x, c.y - R * 0.6f, Colour (0xff120709), c.x, c.y + R * 0.8f, false);
        g.setGradientFill (bg);
        g.fillEllipse (inner);

        ColourGradient glow (Palette::redGlow.withAlpha (0.55f), c.x, c.y,
                             Palette::redGlow.withAlpha (0.0f), c.x + R * 0.85f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (inner);

        g.setColour (Palette::redLight.withAlpha (0.7f));
        g.drawEllipse (inner, jmax (0.6f, R * 0.03f));

        // litera M
        g.setFont (mateoFont (R * 1.12f, true));
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawText ("M", inner.translated (0.0f, R * 0.05f), Justification::centred, false);
        g.setColour (Colours::white);
        g.drawText ("M", inner, Justification::centred, false);
        g.setColour (Palette::redLight.withAlpha (0.35f));
        g.drawText ("M", inner.translated (0.0f, -R * 0.02f), Justification::centred, false);

        // odblask szkła
        ColourGradient gloss (Colours::white.withAlpha (0.25f), c.x, c.y - R, Colours::white.withAlpha (0.0f), c.x, c.y, false);
        g.setGradientFill (gloss);
        g.fillEllipse (inner.withHeight (inner.getHeight() * 0.55f));
    }

    void drawScrew (Graphics& g, Point<float> c, float r, float angle)
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r + 0.6f, c.y - r + 1.0f, 2.0f * r, 2.0f * r);
        ColourGradient grad (Colour (0xffeeeeee), c.x - r * 0.5f, c.y - r * 0.7f, Colour (0xff6f6f73), c.x + r * 0.6f, c.y + r, true);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r, 0.7f);

        const auto d = dirFromAngle (angle);
        const Point<float> p (-d.y, d.x);
        g.setColour (Colour (0xff3a3a3e));
        g.drawLine ({ c - d * (r * 0.65f), c + d * (r * 0.65f) }, r * 0.28f);
        g.drawLine ({ c - p * (r * 0.65f), c + p * (r * 0.65f) }, r * 0.28f);
    }

    //==============================================================================
    TapeLookAndFeel::TapeLookAndFeel()
    {
        setColour (PopupMenu::backgroundColourId,            Palette::graphite);
        setColour (PopupMenu::textColourId,                  Palette::textLight);
        setColour (PopupMenu::headerTextColourId,            Palette::redLight);
        setColour (PopupMenu::highlightedBackgroundColourId, Palette::redDeep);
        setColour (PopupMenu::highlightedTextColourId,       Colours::white);

        setColour (ComboBox::textColourId,       Palette::textLight);
        setColour (ComboBox::backgroundColourId, Colour (0xff120e11));
        setColour (ComboBox::outlineColourId,    Palette::redDeep);
        setColour (ComboBox::arrowColourId,      Palette::redLight);

        setColour (TextButton::buttonColourId,   Colour (0xff221c20));
        setColour (TextButton::buttonOnColourId, Palette::redDeep);
        setColour (TextButton::textColourOffId,  Palette::textLight);
        setColour (TextButton::textColourOnId,   Colours::white);

        setColour (Label::textColourId, Palette::textLight);
        setColour (BubbleComponent::backgroundColourId, Palette::graphite);
        setColour (BubbleComponent::outlineColourId,    Palette::redDeep);
        setColour (TooltipWindow::textColourId, Palette::textLight);
    }

    void TapeLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                             float start, float end, Slider& s)
    {
        const auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f * 0.86f;
        const auto locked = s.getProperties().getWithDefault ("locked", false);
        const float lockedPos = (float) (double) s.getProperties().getWithDefault ("lockedPos", 0.0);
        const float shown = (bool) locked ? lockedPos : pos;
        if ((bool) s.getProperties().getWithDefault ("chicken", false))
            drawChickenHead (g, area.getCentre(), R, start + shown * (end - start), s.isMouseOverOrDragging());
        else
            drawBlackKnob (g, area.getCentre(), R, start + shown * (end - start), s.isMouseOverOrDragging(), (bool) locked);
    }

    void TapeLookAndFeel::drawComboBox (Graphics& g, int width, int height, bool, int, int, int, int, ComboBox& box)
    {
        auto r = Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        const float corner = (float) height * 0.25f;

        ColourGradient bg (Colour (0xff1d171b), 0.0f, 0.0f, Colour (0xff0d0a0c), 0.0f, (float) height, false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, corner);

        g.setColour (box.isMouseOver (true) ? Palette::redGlow : Palette::redDeep.withAlpha (0.8f));
        g.drawRoundedRectangle (r, corner, 1.2f);

        // strzałka
        const float aw = (float) height * 0.28f;
        const float ax = (float) width - (float) height * 0.55f;
        const float ay = (float) height * 0.5f;
        Path arrow;
        arrow.addTriangle (ax - aw * 0.5f, ay - aw * 0.25f, ax + aw * 0.5f, ay - aw * 0.25f, ax, ay + aw * 0.35f);
        g.setColour (Palette::redLight);
        g.fillPath (arrow);
    }

    Font TapeLookAndFeel::getComboBoxFont (ComboBox& box)
    {
        return mateoFont (jmin (15.0f, (float) box.getHeight() * 0.52f), true);
    }

    void TapeLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
    {
        label.setBounds (8, 1, box.getWidth() - box.getHeight() - 8, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    Font TapeLookAndFeel::getPopupMenuFont()
    {
        return mateoFont (15.0f);
    }

    void TapeLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float corner = r.getHeight() * 0.3f;
        const bool on = b.getToggleState();

        Colour top = on ? Palette::red : Colour (0xff2b2428);
        Colour bot = on ? Palette::redDeep : Colour (0xff141013);
        if (over) { top = top.brighter (0.12f); bot = bot.brighter (0.12f); }
        if (down) std::swap (top, bot);

        ColourGradient grad (top, 0.0f, r.getY(), bot, 0.0f, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, corner);

        g.setColour (Colours::white.withAlpha (0.10f));
        g.drawLine (r.getX() + corner, r.getY() + 1.0f, r.getRight() - corner, r.getY() + 1.0f, 1.0f);
        g.setColour (over ? Palette::redGlow : Palette::redDeep.withAlpha (0.7f));
        g.drawRoundedRectangle (r, corner, 1.0f);
    }

    Font TapeLookAndFeel::getTextButtonFont (TextButton&, int buttonHeight)
    {
        return mateoFont (jmin (14.0f, (float) buttonHeight * 0.48f), true);
    }

    void TapeLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
    {
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (body.translated (0.0f, 2.0f), 5.0f);
        g.setColour (Palette::graphite);
        g.fillRoundedRectangle (body, 5.0f);
        g.setColour (Palette::redGlow);
        g.drawRoundedRectangle (body.reduced (0.5f), 5.0f, 1.2f);
    }

    Font TapeLookAndFeel::getSliderPopupFont (Slider&)       { return mateoFont (14.0f, true); }
    int  TapeLookAndFeel::getSliderPopupPlacement (Slider&)  { return BubbleComponent::above; }

    void TapeLookAndFeel::drawTooltip (Graphics& g, const String& text, int width, int height)
    {
        auto r = Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
        g.setColour (Palette::graphite);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (Palette::redDeep);
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);

        AttributedString s;
        s.setJustification (Justification::centredLeft);
        s.append (text, mateoFont (13.5f), Palette::textLight);
        TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (s, (float) width - 16.0f);
        layout.draw (g, r.reduced (8.0f, 5.0f));
    }

    Rectangle<int> TapeLookAndFeel::getTooltipBounds (const String& tipText, Point<int> screenPos, Rectangle<int> parentArea)
    {
        AttributedString s;
        s.append (tipText, mateoFont (13.5f), Palette::textLight);
        TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (s, 320.0f);

        const int w = (int) (layout.getWidth() + 20.0f);
        const int h = (int) (layout.getHeight() + 12.0f);
        return Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                               screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6,
                               w, h).constrainedWithin (parentArea);
    }
}
