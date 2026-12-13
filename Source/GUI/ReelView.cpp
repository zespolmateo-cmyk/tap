#include "ReelView.h"
#include "Layout.h"
#include "TapeLookAndFeel.h"
#include "Common/Params.h"

namespace mtp
{
    using namespace juce;

    ReelView::ReelView (int s) : side (s)
    {
        setInterceptsMouseClicks (false, false);
        setOpaque (false);
        angle = side == 0 ? 0.4f : 1.9f;
    }

    float ReelView::getPackRadius() const { return side == 0 ? layout::packL : layout::packR; }

    Rectangle<float> ReelView::baseBounds() const
    {
        const auto c = layout::reelCentre (side);
        const float m = 14.0f;
        const float top = layout::deck().getY();
        return { c.x - layout::reelR - m, top, 2.0f * (layout::reelR + m), c.y + layout::reelR + m + 6.0f - top };
    }

    Point<float> ReelView::localCentre() const
    {
        const float s = (float) getWidth() / baseBounds().getWidth();
        const auto c = layout::reelCentre (side);
        return { (layout::reelR + 14.0f) * s, (c.y - layout::deck().getY()) * s };
    }

    void ReelView::setTape (int t)
    {
        if (t != tape || ! reelImage.isValid())
        {
            tape = t;
            render();
            repaint();
        }
    }

    void ReelView::advance (float radians)
    {
        angle = std::fmod (angle + radians, MathConstants<float>::twoPi);
        repaint();
    }

    void ReelView::resized()
    {
        render();
    }

    void ReelView::render()
    {
        if (getWidth() <= 0)
            return;

        const float s  = (float) getWidth() / baseBounds().getWidth();
        const float R  = layout::reelR * s;
        const int   D  = (int) std::ceil (2.0f * R) + 4;
        reelImage = Image (Image::ARGB, D, D, true);
        Graphics g (reelImage);
        const Point<float> c ((float) D * 0.5f, (float) D * 0.5f);

        const auto& tt = tapeType (tape);
        const Colour tint (tt.reel), dark (tt.reelDark);

        // ---- nawój taśmy -------------------------------------------------------------------
        const float pr = getPackRadius() * s;
        {
            ColourGradient pack (Colour (0xff3a2a1e), c.x - pr * 0.5f, c.y - pr * 0.6f, Colour (0xff140d08), c.x + pr * 0.6f, c.y + pr * 0.7f, true);
            g.setGradientFill (pack);
            g.fillEllipse (c.x - pr, c.y - pr, 2.0f * pr, 2.0f * pr);
            Random rng (tape * 31 + side);
            for (float rr = R * 0.30f; rr < pr; rr += jmax (0.8f, 1.6f * s))
            {
                g.setColour ((rng.nextBool() ? Colours::white : Colours::black).withAlpha (0.03f + rng.nextFloat() * 0.05f));
                g.drawEllipse (c.x - rr, c.y - rr, 2.0f * rr, 2.0f * rr, 0.7f * s);
            }
            ColourGradient sheen (Colours::white.withAlpha (0.12f), c.x - pr * 0.3f, c.y - pr * 0.8f, Colours::white.withAlpha (0.0f), c.x, c.y, true);
            g.setGradientFill (sheen);
            g.fillEllipse (c.x - pr, c.y - pr, 2.0f * pr, 2.0f * pr);
            g.setColour (Colour (0xff5a4232));
            g.drawEllipse (c.x - pr, c.y - pr, 2.0f * pr, 2.0f * pr, 1.2f * s);
        }

        // ---- kołnierz z trzema oknami --------------------------------------------------------
        Path flange;
        flange.setUsingNonZeroWinding (false);
        flange.addEllipse (c.x - R, c.y - R, 2.0f * R, 2.0f * R);

        Path windows;
        for (int i = 0; i < 3; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / 3.0f;
            Path w;
            const float ro = R * 0.86f, ri = R * 0.36f;
            const float ho = 0.50f, hi = 0.36f;
            w.startNewSubPath (c.x + std::sin (a - hi) * ri, c.y - std::cos (a - hi) * ri);
            w.lineTo (c.x + std::sin (a - ho) * ro, c.y - std::cos (a - ho) * ro);
            w.addCentredArc (c.x, c.y, ro, ro, 0.0f, a - ho, a + ho);
            w.lineTo (c.x + std::sin (a + hi) * ri, c.y - std::cos (a + hi) * ri);
            w.addCentredArc (c.x, c.y, ri, ri, 0.0f, a + hi, a - hi);
            w.closeSubPath();
            windows.addPath (w.createPathWithRoundedCorners (R * 0.09f));
        }
        flange.addPath (windows);

        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillPath (windows, AffineTransform::translation (2.0f * s, 3.0f * s));

        {
            Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (flange);
            fillAngularMetal (g, c, R, 0.78f, 0.22f, tint);
            ColourGradient rad (Colours::white.withAlpha (0.18f), c.x - R * 0.4f, c.y - R * 0.5f, dark.withAlpha (0.35f), c.x + R * 0.7f, c.y + R * 0.8f, true);
            g.setGradientFill (rad);
            g.fillEllipse (c.x - R, c.y - R, 2.0f * R, 2.0f * R);

            // drobne koncentryczne rysy (toczenie)
            for (float rr = R * 0.30f; rr < R; rr += 3.0f * s)
            {
                g.setColour (Colours::white.withAlpha (0.035f));
                g.drawEllipse (c.x - rr, c.y - rr, 2.0f * rr, 2.0f * rr, 0.6f * s);
            }
        }

        // fazowania krawędzi okien i obrzeża
        g.setColour (dark.withAlpha (0.9f));
        g.strokePath (windows, PathStrokeType (2.2f * s));
        g.setColour (Colours::white.withAlpha (0.35f));
        g.strokePath (windows, PathStrokeType (0.8f * s), AffineTransform::translation (0.0f, 1.2f * s));
        g.setColour (dark);
        g.drawEllipse (c.x - R + 1.0f, c.y - R + 1.0f, 2.0f * R - 2.0f, 2.0f * R - 2.0f, 2.0f * s);
        g.setColour (Colours::white.withAlpha (0.45f));
        g.drawEllipse (c.x - R + 3.0f * s, c.y - R + 3.0f * s, 2.0f * R - 6.0f * s, 2.0f * R - 6.0f * s, 0.8f * s);

        // ---- piasta ---------------------------------------------------------------------------
        const float hr = R * 0.27f;
        g.setColour (Colours::black.withAlpha (0.4f));
        g.fillEllipse (c.x - hr + 2.0f * s, c.y - hr + 3.0f * s, 2.0f * hr, 2.0f * hr);
        ColourGradient hub (Colour (0xff3a3a3e), c.x - hr * 0.5f, c.y - hr * 0.6f, Colour (0xff050505), c.x + hr * 0.6f, c.y + hr * 0.8f, true);
        g.setGradientFill (hub);
        g.fillEllipse (c.x - hr, c.y - hr, 2.0f * hr, 2.0f * hr);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawEllipse (c.x - hr * 0.75f, c.y - hr * 0.75f, hr * 1.5f, hr * 1.5f, 1.0f * s);
        for (int i = 0; i < 3; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / 3.0f + 0.5f;
            const Point<float> d (std::sin (a), -std::cos (a));
            g.setColour (Colour (0xff1a1a1c));
            g.drawLine ({ c + d * (hr * 0.25f), c + d * (hr * 0.62f) }, hr * 0.16f);
        }
        g.setColour (Colour (0xff000000));
        g.fillEllipse (c.x - hr * 0.22f, c.y - hr * 0.22f, hr * 0.44f, hr * 0.44f);

        for (int i = 0; i < 3; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / 3.0f + 1.05f;
            drawScrew (g, { c.x + std::sin (a) * R * 0.33f, c.y - std::cos (a) * R * 0.33f }, R * 0.032f, a);
        }

        // ---- logo M, MATEO i nazwa taśmy na ramionach kołnierza --------------------------------
        const float spoke = MathConstants<float>::pi / 3.0f;   // ramiona między oknami: 60°, 180°, 300°
        {
            const float a = spoke;
            const Point<float> p (c.x + std::sin (a) * R * 0.62f, c.y - std::cos (a) * R * 0.62f);
            drawMLogo (g, Rectangle<float> (R * 0.24f, R * 0.24f).withCentre (p));
        }

        auto drawSpokeText = [&] (float a, const String& text, float height, Colour col)
        {
            Graphics::ScopedSaveState ss (g);
            g.addTransform (AffineTransform::rotation (a, c.x, c.y));
            const Rectangle<float> box (c.x - R * 0.4f, c.y - R * 0.66f - height * 0.6f, R * 0.8f, height * 1.2f);
            g.setFont (mateoFont (height, true).withExtraKerningFactor (0.12f));
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawText (text, box.translated (0.0f, 0.8f * s), Justification::centred, false);
            g.setColour (col);
            g.drawText (text, box, Justification::centred, false);
        };

        const bool darkReel = tint.getPerceivedBrightness() < 0.45f;
        const Colour ink = darkReel ? Colour (0xffe8e4dc) : Colour (0xff1c1612);
        drawSpokeText (3.0f * spoke, "MATEO", R * 0.11f, ink);
        drawSpokeText (5.0f * spoke, tt.code, R * 0.085f, ink);
    }

    void ReelView::paint (Graphics& g)
    {
        if (! reelImage.isValid())
            return;

        const float s = (float) getWidth() / baseBounds().getWidth();
        const auto c = localCentre();
        const float R = layout::reelR * s;

        // cień (nie obraca się)
        for (int i = 0; i < 6; ++i)
        {
            const float e = R * (1.0f + (float) i * 0.012f);
            g.setColour (Colours::black.withAlpha (0.07f));
            g.fillEllipse (c.x - e + 6.0f * s, c.y - e + 10.0f * s, 2.0f * e, 2.0f * e);
        }

        g.setOpacity (1.0f);
        g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
        const float half = (float) reelImage.getWidth() * 0.5f;
        g.drawImageTransformed (reelImage, AffineTransform::translation (-half, -half).rotated (angle).translated (c.x, c.y));

        // stałe odbicie światła na kołnierzu
        ColourGradient light (Colours::white.withAlpha (0.10f), c.x - R * 0.5f, c.y - R * 0.7f, Colours::white.withAlpha (0.0f), c.x, c.y, true);
        g.setGradientFill (light);
        g.fillEllipse (c.x - R, c.y - R, 2.0f * R, 2.0f * R);
    }
}
