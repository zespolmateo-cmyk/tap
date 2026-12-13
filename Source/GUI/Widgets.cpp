#include "Widgets.h"
#include "Common/Params.h"
#include "Layout.h"

namespace mtp
{
    using namespace juce;

    static Point<float> polar (Point<float> c, float a, float r) { return { c.x + std::sin (a) * r, c.y - std::cos (a) * r }; }

    static void drawHexNut (Graphics& g, Point<float> c, float r)
    {
        Path hex;
        for (int i = 0; i < 6; ++i)
        {
            const float a = MathConstants<float>::pi / 6.0f + (float) i * MathConstants<float>::pi / 3.0f;
            const Point<float> p (c.x + std::cos (a) * r, c.y + std::sin (a) * r);
            if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
        }
        hex.closeSubPath();
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillPath (hex, AffineTransform::translation (r * 0.1f, r * 0.2f));
        ColourGradient nut (Colour (0xffeeeeee), c.x - r, c.y - r, Colour (0xff5f6066), c.x + r, c.y + r, false);
        g.setGradientFill (nut);
        g.fillPath (hex);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.strokePath (hex, PathStrokeType (jmax (0.6f, r * 0.08f)));
        const float ir = r * 0.6f;
        ColourGradient ring (Colour (0xff3e3f44), c.x, c.y - ir, Colour (0xffd0d0d4), c.x, c.y + ir, false);
        g.setGradientFill (ring);
        g.fillEllipse (c.x - ir, c.y - ir, 2.0f * ir, 2.0f * ir);
    }

    static void drawLed (Graphics& g, Point<float> c, float r, Colour col, bool on)
    {
        if (on)
        {
            for (int i = 4; i >= 1; --i)
            {
                g.setColour (col.withAlpha (0.10f * (float) (5 - i)));
                g.fillEllipse (c.x - r * (1.0f + (float) i * 0.5f), c.y - r * (1.0f + (float) i * 0.5f),
                               2.0f * r * (1.0f + (float) i * 0.5f), 2.0f * r * (1.0f + (float) i * 0.5f));
            }
        }
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillEllipse (c.x - r * 1.25f, c.y - r * 1.25f, r * 2.5f, r * 2.5f);
        ColourGradient led (on ? col.brighter (0.6f) : col.darker (2.2f), c.x - r * 0.3f, c.y - r * 0.4f,
                            on ? col : col.darker (3.0f), c.x + r, c.y + r, true);
        g.setGradientFill (led);
        g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
        g.setColour (Colours::white.withAlpha (on ? 0.7f : 0.25f));
        g.fillEllipse (c.x - r * 0.45f, c.y - r * 0.55f, r * 0.5f, r * 0.4f);
    }

    //==============================================================================
    TapeKnob::TapeKnob (Config c) : cfg (std::move (c))
    {
        slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (cfg.startAngle, cfg.endAngle, true);
        slider.setMouseDragSensitivity (cfg.chicken ? 110 : 240);
        slider.getProperties().set ("chicken", cfg.chicken);
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }

    void TapeKnob::setLocked (bool shouldLock, float lockedPos)
    {
        locked = shouldLock;
        slider.getProperties().set ("locked", shouldLock);
        slider.getProperties().set ("lockedPos", (double) lockedPos);
        slider.setEnabled (! shouldLock);
        slider.repaint();
        repaint();
    }

    float TapeKnob::currentNormalised() const
    {
        return (float) const_cast<Slider&> (slider).valueToProportionOfLength (slider.getValue());
    }

    void TapeKnob::resized()
    {
        const float side = cfg.knobR * 2.0f / 0.86f * k();
        slider.setBounds (Rectangle<float> (side, side).withCentre (centre()).toNearestInt());
    }

    void TapeKnob::paint (Graphics& g)
    {
        const float kk = k();
        const auto c = centre();
        const float span = cfg.endAngle - cfg.startAngle;
        const Colour scaleCol (0xffdcd6ca);

        // kreski skali
        if (cfg.ticks > 1)
        {
            for (int i = 0; i < cfg.ticks; ++i)
            {
                const float pos = (float) i / (float) (cfg.ticks - 1);
                const float a = cfg.startAngle + pos * span;
                bool major = false;
                for (auto& l : cfg.labels) if (std::abs (l.first - pos) < 0.01f) major = true;
                g.setColour (scaleCol.withAlpha (major ? 0.95f : 0.6f));
                g.drawLine ({ polar (c, a, cfg.tickR * kk), polar (c, a, (cfg.tickR + (major ? 7.0f : 4.0f)) * kk) },
                            (major ? 1.6f : 1.0f) * kk);
            }
        }

        // opisy (+ lampki przełącznika)
        const int n = (int) cfg.labels.size();
        const int active = n > 1 ? roundToInt (currentNormalised() * (float) (n - 1)) : -1;
        g.setFont (mateoFont (cfg.labelFont * kk, true));
        for (int i = 0; i < n; ++i)
        {
            const auto& l = cfg.labels[(size_t) i];
            const float a = cfg.startAngle + l.first * span;
            const auto p = polar (c, a, cfg.labelR * kk);
            const bool lit = cfg.lamps && i == active;

            if (cfg.lamps)
                drawLed (g, polar (c, a, (cfg.tickR + 4.0f) * kk), 2.6f * kk, Palette::amber, lit);

            g.setColour (lit ? Palette::amber : scaleCol);
            g.drawText (l.second, Rectangle<float> (46.0f * kk, 13.0f * kk).withCentre (p), Justification::centred, false);
        }

        // czerwony znacznik kalibracji
        if (cfg.calPos >= 0.0f)
        {
            const float a = cfg.startAngle + cfg.calPos * span;
            const Point<float> d (std::sin (a), -std::cos (a));
            const Point<float> pp (-d.y, d.x);
            const auto tip  = c + d * ((cfg.tickR - 1.0f) * kk);
            const auto base = c + d * ((cfg.tickR + 8.0f) * kk);
            Path flag;
            flag.startNewSubPath (tip);
            flag.lineTo (base + pp * (4.5f * kk));
            flag.lineTo (base + d * (3.0f * kk) + pp * (2.0f * kk));
            flag.lineTo (base + d * (3.0f * kk) - pp * (2.0f * kk));
            flag.lineTo (base - pp * (4.5f * kk));
            flag.closeSubPath();
            g.setColour (Colours::black.withAlpha (0.4f));
            g.fillPath (flag, AffineTransform::translation (0.6f * kk, 1.0f * kk));
            ColourGradient fl (Colour (0xffff6a4a), tip.x, tip.y, Colour (0xffc8231b), base.x, base.y, false);
            g.setGradientFill (fl);
            g.fillPath (flag);
        }

        if (cfg.title.isNotEmpty())
        {
            g.setColour (scaleCol);
            g.setFont (mateoFont (9.5f * kk, true).withExtraKerningFactor (0.1f));
            g.drawText (cfg.title, Rectangle<float> (60.0f * kk, 11.0f * kk).withCentre ({ c.x, c.y + (cfg.knobR + 9.0f) * kk }),
                        Justification::centred, false);
        }
    }

    void TapeKnob::paintOverChildren (Graphics& g)
    {
        if (! locked)
            return;
        const float kk = k();
        const auto c = centre();
        auto tag = Rectangle<float> (28.0f * kk, 12.0f * kk).withCentre ({ c.x, c.y + (cfg.knobR + 9.0f) * kk });
        g.setColour (Colour (0xff120d05));
        g.fillRoundedRectangle (tag, 2.5f * kk);
        g.setColour (Palette::amber.withAlpha (0.5f));
        g.drawRoundedRectangle (tag, 2.5f * kk, 0.8f);
        g.setColour (Palette::amber);
        g.setFont (mateoFont (9.0f * kk, true).withExtraKerningFactor (0.1f));
        g.drawText ("CAL", tag, Justification::centred, false);
    }

    //==============================================================================
    BatToggle::BatToggle (const String& title, const String& l, const String& r) : Button (title), left (l), right (r)
    {
        setClickingTogglesState (true);
    }

    void BatToggle::paintButton (Graphics& g, bool over, bool)
    {
        const float k = (float) getWidth() / 100.0f;
        const bool on = getToggleState();
        const Colour txt (0xffdcd6ca);

        g.setColour (txt);
        g.setFont (mateoFont (11.0f * k, true).withExtraKerningFactor (0.05f));
        g.drawText (getName(), Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 14.0f * k), Justification::centred, false);

        g.setFont (mateoFont (11.0f * k, true));
        g.setColour (on ? txt.withAlpha (0.55f) : txt);
        g.drawText (left,  Rectangle<float> (0.0f, 30.0f * k, 26.0f * k, 18.0f * k), Justification::centredRight, false);
        g.setColour (on ? txt : txt.withAlpha (0.55f));
        g.drawText (right, Rectangle<float> (74.0f * k, 30.0f * k, 26.0f * k, 18.0f * k), Justification::centredLeft, false);

        // gniazdo
        const Point<float> c (50.0f * k, 39.0f * k);
        auto slot = Rectangle<float> (40.0f * k, 18.0f * k).withCentre (c);
        g.setColour (Colour (0xff050505));
        g.fillRoundedRectangle (slot, 9.0f * k);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (slot.translated (0.0f, 0.6f * k), 9.0f * k, 0.8f);

        drawHexNut (g, c, 8.0f * k);

        // dźwignia
        const float dir = on ? 1.0f : -1.0f;
        const Point<float> tip (c.x + dir * 17.0f * k, c.y);
        Path lever;
        lever.startNewSubPath (c.x, c.y - 3.2f * k);
        lever.lineTo (tip.x, tip.y - 2.2f * k);
        lever.lineTo (tip.x, tip.y + 2.2f * k);
        lever.lineTo (c.x, c.y + 3.2f * k);
        lever.closeSubPath();
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillPath (lever, AffineTransform::translation (1.5f * k, 3.0f * k));
        ColourGradient metal (Colour (0xff8a8b90), 0.0f, c.y - 3.0f * k, Colour (0xff6a6b70), 0.0f, c.y + 3.0f * k, false);
        metal.addColour (0.35, Colour (0xfffafafc));
        g.setGradientFill (metal);
        g.fillPath (lever);
        ColourGradient ball (Colours::white, tip.x - 2.0f * k, tip.y - 2.5f * k, Colour (0xff6f7075), tip.x + 4.0f * k, tip.y + 4.0f * k, true);
        g.setGradientFill (ball);
        g.fillEllipse (tip.x - 4.4f * k, tip.y - 4.4f * k, 8.8f * k, 8.8f * k);
        g.setColour (Colours::black.withAlpha (0.4f));
        g.drawEllipse (tip.x - 4.4f * k, tip.y - 4.4f * k, 8.8f * k, 8.8f * k, 0.6f * k);

        if (over)
        {
            g.setColour (Palette::redGlow.withAlpha (0.3f));
            g.drawRoundedRectangle (slot.expanded (2.0f * k), 10.0f * k, 1.2f * k);
        }
    }

    //==============================================================================
    CreamButton::CreamButton (const String& label, bool amberLamp) : Button (label), amber (amberLamp) {}

    void CreamButton::paintButton (Graphics& g, bool over, bool down)
    {
        const float k = (float) getWidth() / 80.0f;
        const bool on = getToggleState();

        g.setColour (Palette::ink);
        g.setFont (mateoFont (11.5f * k, true));
        g.drawText (getName(), Rectangle<float> (0.0f, 0.0f, (float) getWidth(), 13.0f * k), Justification::centred, false);

        auto bezel = Rectangle<float> (12.0f * k, 17.0f * k, 56.0f * k, 36.0f * k);
        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (bezel.translated (1.0f * k, 2.0f * k), 4.0f * k);
        ColourGradient bz (Colour (0xff2b2b2e), 0.0f, bezel.getY(), Colour (0xff0b0b0c), 0.0f, bezel.getBottom(), false);
        g.setGradientFill (bz);
        g.fillRoundedRectangle (bezel, 4.0f * k);

        // dioda
        if (! amber)
            drawLed (g, { bezel.getCentreX(), bezel.getY() + 7.0f * k }, 3.2f * k, Palette::ledGreen, on);

        // kremowy klawisz
        auto cap = Rectangle<float> (40.0f * k, 18.0f * k).withCentre ({ bezel.getCentreX(), bezel.getBottom() - 12.5f * k });
        if (amber) cap = bezel.reduced (6.0f * k, 5.0f * k);
        if (down) cap = cap.translated (0.0f, 1.0f * k);

        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (cap.translated (0.0f, 1.5f * k), 3.0f * k);
        ColourGradient cg (Colour (0xfffbf3d8), cap.getX(), cap.getY(), Colour (0xffd7c79a), cap.getX(), cap.getBottom(), false);
        if (over) { cg = ColourGradient (Colour (0xfffff8e2), cap.getX(), cap.getY(), Colour (0xffe2d3a8), cap.getX(), cap.getBottom(), false); }
        g.setGradientFill (cg);
        g.fillRoundedRectangle (cap, 3.0f * k);
        g.setColour (Colours::white.withAlpha (0.7f));
        g.drawLine (cap.getX() + 3.0f * k, cap.getY() + 1.0f * k, cap.getRight() - 3.0f * k, cap.getY() + 1.0f * k, 1.0f * k);
        g.setColour (Colour (0xff8d7f5c));
        g.drawRoundedRectangle (cap, 3.0f * k, 0.8f * k);

        if (amber)
        {
            auto lamp = Rectangle<float> (cap.getWidth() * 0.45f, cap.getHeight() * 0.42f).withCentre (cap.getCentre());
            if (on)
            {
                g.setColour (Palette::amber.withAlpha (0.35f));
                g.fillRoundedRectangle (lamp.expanded (2.0f * k), 2.5f * k);
            }
            ColourGradient lg (on ? Colour (0xffffe08a) : Colour (0xffcfc2a0), lamp.getCentreX(), lamp.getY(),
                               on ? Palette::amber : Colour (0xffa99a76), lamp.getCentreX(), lamp.getBottom(), false);
            g.setGradientFill (lg);
            g.fillRoundedRectangle (lamp, 2.0f * k);
            g.setColour (Colours::black.withAlpha (0.25f));
            g.drawRoundedRectangle (lamp, 2.0f * k, 0.6f * k);
        }
    }

    //==============================================================================
    PowerRocker::PowerRocker() : Button ("POWER") { setClickingTogglesState (true); }

    void PowerRocker::paintButton (Graphics& g, bool over, bool)
    {
        const float k = (float) getWidth() / 38.0f;
        const bool on = getToggleState();
        auto frame = getLocalBounds().toFloat().reduced (2.0f * k);

        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillRoundedRectangle (frame.translated (1.0f * k, 2.0f * k), 3.0f * k);
        g.setColour (Colour (0xff050505));
        g.fillRoundedRectangle (frame, 3.0f * k);
        g.setColour (Colours::white.withAlpha (0.15f));
        g.drawRoundedRectangle (frame, 3.0f * k, 0.8f);

        auto rocker = frame.reduced (4.0f * k);
        const float mid = rocker.getCentreY();
        auto top = rocker.withBottom (mid), bot = rocker.withTop (mid);

        // wciśnięta połowa jest ciemniejsza, wystająca ma połysk
        auto drawHalf = [&] (Rectangle<float> r, bool pressed, bool isTop)
        {
            ColourGradient gr (pressed ? Colour (0xff111113) : Colour (0xff4a4a50), 0.0f, isTop ? r.getY() : r.getBottom(),
                               pressed ? Colour (0xff1d1d20) : Colour (0xff151517), 0.0f, isTop ? r.getBottom() : r.getY(), false);
            g.setGradientFill (gr);
            g.fillRect (r);
        };
        drawHalf (top, on, true);
        drawHalf (bot, ! on, false);
        g.setColour (Colours::black);
        g.drawLine (rocker.getX(), mid, rocker.getRight(), mid, 1.0f * k);

        g.setColour (Colours::white.withAlpha (0.85f));
        g.drawLine (rocker.getCentreX(), top.getY() + 5.0f * k, rocker.getCentreX(), top.getBottom() - 5.0f * k, 1.6f * k);
        g.drawEllipse (Rectangle<float> (8.0f * k, 8.0f * k).withCentre (bot.getCentre()), 1.4f * k);

        if (over)
        {
            g.setColour (Palette::redGlow.withAlpha (0.35f));
            g.drawRoundedRectangle (frame.expanded (1.0f * k), 3.5f * k, 1.2f * k);
        }
    }

    //==============================================================================
    GridDisplay::GridDisplay() { setRepaintsOnMouseActivity (false); }

    void GridDisplay::setSelection (int tape, int cal, int head)
    {
        if (tape != sel[0] || cal != sel[1] || head != sel[2])
        {
            sel[0] = tape; sel[1] = cal; sel[2] = head;
            repaint();
        }
    }

    Rectangle<float> GridDisplay::cell (int col, int row) const
    {
        const float k = (float) getWidth() / 280.0f;
        const float rowH = 22.0f, gap = (150.0f - 6.0f * rowH) / 5.0f;
        return { layout::gridColX[col] * k, (float) row * (rowH + gap) * k, layout::gridColW[col] * k, rowH * k };
    }

    bool GridDisplay::cellToValue (int col, int row, int& value) const
    {
        if (col == 0 && row < kNumTapes) { value = row; return true; }
        if (col == 1 && row < 4) { value = 3 - row; return true; }
        if (col == 2 && row < 3) { value = 2 - row; return true; }
        return false;
    }

    void GridDisplay::paint (Graphics& g)
    {
        const float k = (float) getWidth() / 280.0f;
        const auto calN = calNames(), headN = headNames();

        for (int col = 0; col < 3; ++col)
            for (int row = 0; row < 6; ++row)
            {
                auto r = cell (col, row);
                g.setColour (Colours::black.withAlpha (0.35f));
                g.fillRoundedRectangle (r.translated (0.0f, 1.2f * k), 3.0f * k);
                ColourGradient glass (Colour (0xff2d2b29), 0.0f, r.getY(), Colour (0xff121110), 0.0f, r.getBottom(), false);
                g.setGradientFill (glass);
                g.fillRoundedRectangle (r, 3.0f * k);
                g.setColour (Colours::black);
                g.drawRoundedRectangle (r, 3.0f * k, 0.8f * k);

                int value;
                if (! cellToValue (col, row, value))
                    continue;

                const bool selected = value == sel[col];
                const String text = col == 0 ? String (tapeType (value).code) : (col == 1 ? calN[value] : headN[value]);

                if (col == hoverCol && row == hoverRow && ! selected)
                {
                    g.setColour (Colours::white.withAlpha (0.06f));
                    g.fillRoundedRectangle (r, 3.0f * k);
                }

                g.setFont (mateoFont ((col == 0 ? 12.5f : 15.0f) * k, true));
                if (selected)
                {
                    g.setColour (Palette::amber.withAlpha (0.25f));
                    g.drawText (text, r.translated (0.0f, 0.5f * k).expanded (1.5f * k), Justification::centred, false);
                    g.setColour (Palette::amber.withAlpha (0.12f));
                    g.fillRoundedRectangle (r.reduced (1.0f * k), 2.5f * k);
                    g.setColour (Palette::amber);
                }
                else
                {
                    g.setColour (Colour (0xff7e7a71));
                }
                g.drawText (text, r, Justification::centred, false);

                // odblask szkła
                g.setColour (Colours::white.withAlpha (0.05f));
                g.fillRoundedRectangle (r.withHeight (r.getHeight() * 0.45f).reduced (1.0f * k, 0.5f * k), 2.5f * k);
            }
    }

    void GridDisplay::mouseDown (const MouseEvent& e)
    {
        for (int col = 0; col < 3; ++col)
            for (int row = 0; row < 6; ++row)
                if (cell (col, row).contains (e.position))
                {
                    int value;
                    if (cellToValue (col, row, value) && onSelect)
                        onSelect (col, value);
                    return;
                }
    }

    void GridDisplay::mouseMove (const MouseEvent& e)
    {
        int hc = -1, hr = -1;
        for (int col = 0; col < 3; ++col)
            for (int row = 0; row < 6; ++row)
                if (cell (col, row).contains (e.position)) { hc = col; hr = row; }
        if (hc != hoverCol || hr != hoverRow)
        {
            hoverCol = hc; hoverRow = hr;
            int v;
            setMouseCursor (hc >= 0 && cellToValue (hc, hr, v) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
            repaint();
        }
    }

    void GridDisplay::mouseExit (const MouseEvent&)
    {
        hoverCol = hoverRow = -1;
        repaint();
    }

    //==============================================================================
    void VUMeter::setLevel (float meanSquare, float peak)
    {
        // 0 VU = sinus o szczycie -18 dBFS
        const float amp = std::sqrt (jmax (0.0f, meanSquare)) * 1.41421356f / 0.12589254f;
        const float target = jlimit (0.0f, 1.12f, amp / 1.41254f);

        // balistyka VU (masa + tłumienie, ok. 300 ms)
        const float omega = 2.0f * MathConstants<float>::pi * 2.2f, zeta = 0.78f;
        const float dt = 1.0f / 30.0f / 4.0f;
        for (int i = 0; i < 4; ++i)
        {
            const float acc = omega * omega * (target - needle) - 2.0f * zeta * omega * velocity;
            velocity += acc * dt;
            needle += velocity * dt;
        }
        needle = jlimit (-0.02f, 1.1f, needle);

        if (peak > 0.89f) peakHold = 12;
        else if (peakHold > 0) --peakHold;
        repaint();
    }

    void VUMeter::paint (Graphics& g)
    {
        const float k = (float) getWidth() / 232.0f;
        auto b = getLocalBounds().toFloat();

        g.setColour (Colour (0xff090909));
        g.fillRoundedRectangle (b, 5.0f * k);
        g.setColour (Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (b.reduced (0.5f), 5.0f * k, 1.0f);

        auto face = Rectangle<float> (8.0f * k, 6.0f * k, 216.0f * k, 118.0f * k);
        {
            ColourGradient lit (Colour (0xffffd98a), face.getCentreX(), face.getBottom(), Colour (0xffe8962e), face.getX(), face.getY(), true);
            g.setGradientFill (lit);
            g.fillRect (face);
            ColourGradient vign (Colours::transparentBlack, face.getCentreX(), face.getCentreY(), Colours::black.withAlpha (0.25f), face.getX(), face.getY(), true);
            g.setGradientFill (vign);
            g.fillRect (face);
        }

        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (face.toNearestInt());

            const Point<float> pivot (face.getCentreX(), face.getY() + 154.0f * k);
            const float rS = 112.0f * k;
            const float maxA = degreesToRadians (46.0f);
            auto angleFor = [maxA] (float defl) { return -maxA + defl * 2.0f * maxA; };
            auto deflDb = [] (float db) { return std::pow (10.0f, db / 20.0f) / 1.41254f; };
            const Colour ink (0xff1a1209), red (0xffd2261c);

            // czerwona strefa 0..+3
            Path redArc;
            redArc.addCentredArc (pivot.x, pivot.y, rS + 3.0f * k, rS + 3.0f * k, 0.0f, angleFor (deflDb (0.0f)), angleFor (1.0f), true);
            g.setColour (red);
            g.strokePath (redArc, PathStrokeType (6.0f * k));
            Path arc;
            arc.addCentredArc (pivot.x, pivot.y, rS, rS, 0.0f, angleFor (deflDb (-20.0f)), angleFor (deflDb (0.0f)), true);
            g.setColour (ink);
            g.strokePath (arc, PathStrokeType (1.3f * k));

            const float marks[]  = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
            const char* labels[] = { "20", "10", "7", "5", "3", "2", "1", "0", "1", "2", "3" };
            g.setFont (mateoFont (12.5f * k, true));
            for (int i = 0; i < 11; ++i)
            {
                const float a = angleFor (deflDb (marks[i]));
                const bool pos = marks[i] > 0.0f;
                g.setColour (marks[i] >= 0.0f ? red : ink);
                g.drawLine ({ polar (pivot, a, rS), polar (pivot, a, rS + 9.0f * k) }, 1.5f * k);
                g.drawText (labels[i], Rectangle<float> (22.0f * k, 14.0f * k).withCentre (polar (pivot, a, rS + 19.0f * k)),
                            Justification::centred, false);
                ignoreUnused (pos);
            }
            for (float db : { -15.0f, -8.5f, -6.0f, -4.0f, -2.5f, -1.5f, -0.5f, 0.5f, 1.5f, 2.5f })
            {
                const float a = angleFor (deflDb (db));
                g.setColour (db >= 0.0f ? red : ink);
                g.drawLine ({ polar (pivot, a, rS), polar (pivot, a, rS + 5.0f * k) }, 1.0f * k);
            }

            g.setFont (mateoFont (16.0f * k, true));
            g.setColour (ink);
            g.drawText ("-", Rectangle<float> (16.0f * k, 16.0f * k).withCentre ({ face.getX() + 14.0f * k, face.getY() + 58.0f * k }), Justification::centred, false);
            g.setColour (red);
            g.drawText ("+", Rectangle<float> (16.0f * k, 16.0f * k).withCentre ({ face.getRight() - 14.0f * k, face.getY() + 58.0f * k }), Justification::centred, false);

            g.setColour (ink);
            g.setFont (mateoFont (15.0f * k, true));
            g.drawText ("VU", Rectangle<float> (60.0f * k, 16.0f * k).withCentre ({ face.getCentreX(), face.getY() + 82.0f * k }), Justification::centred, false);
            g.setColour (ink.withAlpha (0.6f));
            g.setFont (mateoFont (8.0f * k, true).withExtraKerningFactor (0.3f));
            g.drawText ("MATEO", Rectangle<float> (80.0f * k, 10.0f * k).withCentre ({ face.getCentreX(), face.getY() + 98.0f * k }), Justification::centred, false);

            // wskazówka
            const float a = angleFor (needle);
            const auto base = polar (pivot, a, 34.0f * k);
            const auto tip  = polar (pivot, a, rS + 12.0f * k);
            g.setColour (Colours::black.withAlpha (0.25f));
            g.drawLine ({ base.translated (3.0f * k, 3.0f * k), tip.translated (3.0f * k, 3.0f * k) }, 1.6f * k);
            g.setColour (Colour (0xff111111));
            g.drawLine ({ base, tip }, 1.5f * k);

            // szkło
            ColourGradient glass (Colours::white.withAlpha (0.30f), 0.0f, face.getY(), Colours::white.withAlpha (0.0f), 0.0f, face.getY() + face.getHeight() * 0.5f, false);
            g.setGradientFill (glass);
            g.fillRect (face.withHeight (face.getHeight() * 0.5f));
        }

        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawRect (face, 1.5f * k);

        // dioda szczytowa
        drawLed (g, { face.getRight() - 12.0f * k, face.getY() + 11.0f * k }, 3.2f * k, Colour (0xffff2a1f), peakHold > 0);
    }

    //==============================================================================
    void TapeDisplay::setText (const String& a, const String& b)
    {
        if (a != l1 || b != l2) { l1 = a; l2 = b; repaint(); }
    }

    void TapeDisplay::paint (Graphics& g)
    {
        const float k = (float) getWidth() / 164.0f;
        auto r = getLocalBounds().toFloat();
        g.setColour (Colours::black);
        g.fillRoundedRectangle (r, 4.0f * k);
        auto glass = r.reduced (3.0f * k);
        ColourGradient bg (Colour (0xff241807), 0.0f, glass.getY(), Colour (0xff0d0903), 0.0f, glass.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (glass, 3.0f * k);

        g.setFont (mateoFont (13.5f * k, true).withExtraKerningFactor (0.08f));
        auto t1 = glass.withHeight (glass.getHeight() * 0.58f);
        g.setColour (Palette::amber.withAlpha (0.25f));
        g.drawText (l1, t1.expanded (1.0f * k), Justification::centred, false);
        g.setColour (Palette::amber);
        g.drawText (l1, t1, Justification::centred, false);

        g.setFont (mateoFont (9.0f * k, true));
        g.setColour (Palette::amber.withAlpha (0.8f));
        g.drawText (l2, glass.withTrimmedTop (glass.getHeight() * 0.55f), Justification::centred, false);

        g.setColour (Colours::white.withAlpha (0.06f));
        g.fillRoundedRectangle (glass.withHeight (glass.getHeight() * 0.45f), 3.0f * k);
    }

    //==============================================================================
    void HeadLamps::setState (bool i, bool s, bool r)
    {
        if (i != in || s != sy || r != re) { in = i; sy = s; re = r; repaint(); }
    }

    void HeadLamps::paint (Graphics& g)
    {
        const float k = (float) getWidth() / 208.0f;
        const char* names[] = { "ERASE", "SYNC", "REPRO" };
        const bool lit[] = { true, sy, re };
        const Colour cols[] = { Colour (0xffff3b30), Palette::amber, Palette::ledGreen };
        for (int i = 0; i < 3; ++i)
        {
            const float cx = (layout::headX (i) - layout::headLamps().getX()) * k;
            drawLed (g, { cx - 18.0f * k, 11.0f * k }, 2.6f * k, cols[i], lit[i]);
            g.setColour (Colour (0xffd8d2c6));
            g.setFont (mateoFont (9.0f * k, true).withExtraKerningFactor (0.08f));
            g.drawText (names[i], Rectangle<float> (cx - 13.0f * k, 4.0f * k, 40.0f * k, 14.0f * k), Justification::centredLeft, false);
        }
    }

    //==============================================================================
    TapeToast::TapeToast() { setInterceptsMouseClicks (false, false); setAlpha (0.0f); }

    void TapeToast::show (const String& title, const String& subtitle, Colour accent)
    {
        t1 = title; t2 = subtitle; col = accent;
        ticks = 0;
        alpha = 0.0f;
        startTimerHz (30);
    }

    void TapeToast::timerCallback()
    {
        ++ticks;
        if (ticks < 8)        alpha = (float) ticks / 8.0f;
        else if (ticks < 75)  alpha = 1.0f;
        else if (ticks < 90)  alpha = 1.0f - (float) (ticks - 75) / 15.0f;
        else                  { alpha = 0.0f; stopTimer(); }
        setAlpha (alpha);
        repaint();
    }

    void TapeToast::paint (Graphics& g)
    {
        if (alpha <= 0.0f) return;
        const float k = (float) getWidth() / 440.0f;
        auto r = getLocalBounds().toFloat().reduced (2.0f * k);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f * k), 10.0f * k);
        ColourGradient bg (Colour (0xf0201a14), 0.0f, r.getY(), Colour (0xf00a0806), 0.0f, r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 10.0f * k);
        g.setColour (col);
        g.drawRoundedRectangle (r, 10.0f * k, 2.0f * k);

        // mała szpula w kolorze taśmy
        const Point<float> rc (r.getX() + 34.0f * k, r.getCentreY());
        fillAngularMetal (g, rc, 22.0f * k, 0.75f, 0.25f, col);
        g.setColour (Colour (0xff2b1d14));
        g.fillEllipse (rc.x - 13.0f * k, rc.y - 13.0f * k, 26.0f * k, 26.0f * k);
        g.setColour (Colour (0xff111111));
        g.fillEllipse (rc.x - 6.0f * k, rc.y - 6.0f * k, 12.0f * k, 12.0f * k);

        g.setColour (Palette::amber);
        g.setFont (mateoFont (21.0f * k, true).withExtraKerningFactor (0.06f));
        g.drawText (t1, Rectangle<float> (r.getX() + 66.0f * k, r.getY() + 6.0f * k, r.getWidth() - 76.0f * k, 28.0f * k), Justification::centredLeft, false);
        g.setColour (Palette::textLight.withAlpha (0.85f));
        g.setFont (mateoFont (13.0f * k));
        g.drawText (t2, Rectangle<float> (r.getX() + 66.0f * k, r.getY() + 34.0f * k, r.getWidth() - 76.0f * k, 20.0f * k), Justification::centredLeft, true);
    }

    //==============================================================================
    static Path sparklePath (Point<float> c, float r)
    {
        Path p;
        p.startNewSubPath (c.x, c.y - r);
        p.quadraticTo (c.x + r * 0.16f, c.y - r * 0.16f, c.x + r, c.y);
        p.quadraticTo (c.x + r * 0.16f, c.y + r * 0.16f, c.x, c.y + r);
        p.quadraticTo (c.x - r * 0.16f, c.y + r * 0.16f, c.x - r, c.y);
        p.quadraticTo (c.x - r * 0.16f, c.y - r * 0.16f, c.x, c.y - r);
        p.closeSubPath();
        return p;
    }

    AIButton::AIButton() : Button ("AI LISTEN") {}

    void AIButton::setProgress (float p, bool isRunning, bool isThinking)
    {
        progress = p; running = isRunning; thinking = isThinking;
        pulse += 0.12f;
        repaint();
    }

    void AIButton::paintButton (Graphics& g, bool over, bool down)
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        const float corner = r.getHeight() * 0.5f;
        const float k = r.getHeight() / 36.0f;

        if (running)
        {
            const float glow = 0.5f + 0.5f * std::sin (pulse);
            for (int i = 4; i >= 1; --i)
            {
                g.setColour (Palette::redGlow.withAlpha (0.06f * glow * (float) (5 - i)));
                g.fillRoundedRectangle (r.expanded ((float) i * 1.5f), corner + (float) i);
            }
            g.setColour (Colour (0xff140c0d));
            g.fillRoundedRectangle (r, corner);
            Graphics::ScopedSaveState s (g);
            Path clip; clip.addRoundedRectangle (r, corner);
            g.reduceClipRegion (clip);
            ColourGradient fill (Palette::redDeep, r.getX(), 0.0f, Palette::redGlow, r.getX() + r.getWidth() * jmax (0.05f, progress), 0.0f, false);
            g.setGradientFill (fill);
            g.fillRect (r.withWidth (r.getWidth() * jlimit (0.0f, 1.0f, thinking ? 1.0f : progress)));
        }
        else
        {
            Colour top = Palette::redLight, bot = Palette::redDeep;
            if (over) { top = top.brighter (0.1f); bot = bot.brighter (0.1f); }
            if (down) std::swap (top, bot);
            g.setColour (Colours::black.withAlpha (0.4f));
            g.fillRoundedRectangle (r.translated (0.0f, 2.0f), corner);
            ColourGradient grad (top, 0.0f, r.getY(), bot, 0.0f, r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r, corner);
            g.setColour (Colours::white.withAlpha (0.35f));
            g.drawLine (r.getX() + corner, r.getY() + 1.5f, r.getRight() - corner, r.getY() + 1.5f, 1.0f);
        }

        g.setColour (running ? Palette::redGlow : Colours::white.withAlpha (0.6f));
        g.drawRoundedRectangle (r, corner, 1.2f);

        const Point<float> ic (r.getX() + corner + 4.0f * k, r.getCentreY());
        g.setColour (Colours::white);
        g.fillPath (sparklePath (ic, 8.0f * k));
        g.fillPath (sparklePath (ic.translated (8.0f * k, -7.0f * k), 3.5f * k));

        const String caption = thinking ? String ("AI THINKING...")
                             : running  ? ("LISTENING  " + String (roundToInt (progress * 100.0f)) + "%")
                                        : String ("AI LISTEN");
        g.setFont (mateoFont (14.0f * k, true).withExtraKerningFactor (0.06f));
        g.drawText (caption, r.withTrimmedLeft (corner + 16.0f * k), Justification::centred, false);
    }

    //==============================================================================
    void InfoPanel::paint (Graphics& g)
    {
        auto r = getLocalBounds().toFloat();
        const float k = r.getHeight() / 88.0f;
        auto area = r.reduced (10.0f * k, 6.0f * k);
        auto lines = StringArray::fromLines (text);

        TextLayout layout;
        for (float size = 12.0f; size >= 8.0f; size -= 0.4f)
        {
            AttributedString s;
            s.setWordWrap (AttributedString::byWord);
            for (int i = 0; i < lines.size(); ++i)
            {
                const bool first = i == 0;
                const bool warn  = lines[i].startsWith ("UWAGA");
                const auto col = warn ? Colour (0xffffb347)
                               : (lines[i].startsWith (PL ("Ustawienia")) ? Palette::amber
                                                                          : (first ? Palette::textLight : Palette::textDim.brighter (0.25f)));
                s.append (lines[i] + (i < lines.size() - 1 ? "\n" : ""), mateoFont (size * k, first || warn), col);
            }
            layout.createLayout (s, area.getWidth());
            if (layout.getHeight() <= area.getHeight())
                break;
        }
        layout.draw (g, area);
    }
}
