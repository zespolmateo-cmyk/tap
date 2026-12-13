#include "DeckArt.h"
#include "Layout.h"
#include "TapeLookAndFeel.h"
#include <vector>

namespace mtp::DeckArt
{
    using namespace juce;
    namespace L = mtp::layout;

    namespace
    {
        float hash2 (int x, int y, uint32 seed)
        {
            uint32 h = (uint32) x * 374761393u + (uint32) y * 668265263u + seed * 2246822519u;
            h = (h ^ (h >> 13)) * 1274126177u;
            h ^= h >> 16;
            return (float) (h & 0xffffffu) / 16777215.0f;
        }

        float vnoise (float x, float y, uint32 seed)
        {
            const int xi = (int) std::floor (x), yi = (int) std::floor (y);
            float fx = x - (float) xi, fy = y - (float) yi;
            fx = fx * fx * (3.0f - 2.0f * fx);
            fy = fy * fy * (3.0f - 2.0f * fy);
            const float a = hash2 (xi, yi, seed),     b = hash2 (xi + 1, yi, seed);
            const float c = hash2 (xi, yi + 1, seed), d = hash2 (xi + 1, yi + 1, seed);
            return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
        }

        // lakier "crinkle" (jak młotkowy lakier na pokładzie magnetofonu)
        Image makeCrinkle (int w, int h, Colour top, Colour bottom, uint32 seed, float cellPx, float contrast)
        {
            w = jmax (1, w); h = jmax (1, h);
            std::vector<float> hm ((size_t) (w + 1) * (size_t) (h + 1));
            for (int y = 0; y <= h; ++y)
                for (int x = 0; x <= w; ++x)
                {
                    const float fx = (float) x / cellPx, fy = (float) y / cellPx;
                    hm[(size_t) y * (size_t) (w + 1) + (size_t) x] =
                        0.60f * vnoise (fx, fy, seed) + 0.40f * vnoise (fx * 2.1f + 17.0f, fy * 2.1f + 31.0f, seed + 7)
                      + 0.12f * hash2 (x, y, seed + 99);
                }

            Image img (Image::RGB, w, h, false);
            Image::BitmapData bd (img, Image::BitmapData::writeOnly);
            for (int y = 0; y < h; ++y)
            {
                const Colour base = top.interpolatedWith (bottom, (float) y / (float) h);
                const float br = base.getFloatRed(), bg = base.getFloatGreen(), bb = base.getFloatBlue();
                for (int x = 0; x < w; ++x)
                {
                    const float c0 = hm[(size_t) y * (size_t) (w + 1) + (size_t) x];
                    const float c1 = hm[(size_t) (y + 1) * (size_t) (w + 1) + (size_t) (x + 1)];
                    const float shade = 1.0f + contrast * (c0 - c1) * 2.2f + 0.05f * (c0 - 0.55f);
                    bd.setPixelColour (x, y, Colour::fromFloatRGBA (jlimit (0.0f, 1.0f, br * shade + 0.02f * (shade - 1.0f)),
                                                                    jlimit (0.0f, 1.0f, bg * shade + 0.02f * (shade - 1.0f)),
                                                                    jlimit (0.0f, 1.0f, bb * shade + 0.02f * (shade - 1.0f)), 1.0f));
                }
            }
            return img;
        }

        void drawWood (Graphics& g, Rectangle<float> r, bool horizontal, Random& rng)
        {
            ColourGradient wood (Colour (0xff7a4526), horizontal ? 0.0f : r.getX(), horizontal ? r.getY() : 0.0f,
                                 Colour (0xff4e2a15), horizontal ? 0.0f : r.getRight(), horizontal ? r.getBottom() : 0.0f, false);
            wood.addColour (0.5, Colour (0xff935a33));
            g.setGradientFill (wood);
            g.fillRect (r);

            const float len = horizontal ? r.getWidth() : r.getHeight();
            const float thick = horizontal ? r.getHeight() : r.getWidth();
            for (int i = 0; i < 46; ++i)
            {
                const float o0 = rng.nextFloat() * thick;
                const float amp = 0.6f + rng.nextFloat() * 2.2f, freq = 0.006f + rng.nextFloat() * 0.018f, ph = rng.nextFloat() * 6.28f;
                Path p;
                bool first = true;
                for (float t = 0.0f; t <= len; t += 6.0f)
                {
                    const float o = jlimit (0.0f, thick, o0 + amp * std::sin (t * freq + ph));
                    const Point<float> pt = horizontal ? Point<float> (r.getX() + t, r.getY() + o) : Point<float> (r.getX() + o, r.getY() + t);
                    if (first) p.startNewSubPath (pt); else p.lineTo (pt);
                    first = false;
                }
                g.setColour ((rng.nextBool() ? Colour (0xff2c1508) : Colour (0xffc58a5a)).withAlpha (0.10f + rng.nextFloat() * 0.18f));
                g.strokePath (p, PathStrokeType (0.5f + rng.nextFloat() * 1.2f));
            }
        }

        void label (Graphics& g, const String& text, Rectangle<float> r, float size, Colour c, bool bold = true, float kern = 0.05f)
        {
            g.setColour (c);
            g.setFont (mateoFont (size, bold).withExtraKerningFactor (kern));
            g.drawText (text, r, Justification::centred, false);
        }

        // styczna wewnętrzna/zewnętrzna dwóch okręgów
        bool tangent (Point<float> c1, float r1, Point<float> c2, float r2, int k, int pick, Point<float>& p1, Point<float>& p2)
        {
            const auto D = c2 - c1;
            const float d2 = D.x * D.x + D.y * D.y;
            const float cc = (float) k * r2 - r1;
            const float h2 = d2 - cc * cc;
            if (h2 < 0.0f) return false;
            const float h = std::sqrt (h2);
            const Point<float> n ((cc * D.x - (float) pick * h * D.y) / d2, (cc * D.y + (float) pick * h * D.x) / d2);
            p1 = c1 - n * r1;
            p2 = c2 - n * ((float) k * r2);
            return true;
        }

        float angleOf (Point<float> c, Point<float> p) { return std::atan2 (p.x - c.x, -(p.y - c.y)); }

        void drawScratches (Graphics& g, Rectangle<float> area, int count, uint32 seed)
        {
            Random rng ((int64) seed);
            for (int i = 0; i < count; ++i)
            {
                const float x = area.getX() + rng.nextFloat() * area.getWidth();
                const float y = area.getY() + rng.nextFloat() * area.getHeight();
                const float len = 10.0f + rng.nextFloat() * 70.0f;
                const float a = -0.15f + rng.nextFloat() * 0.3f;
                g.setColour (Colours::white.withAlpha (0.03f + rng.nextFloat() * 0.06f));
                g.drawLine (x, y, x + std::cos (a) * len, y + std::sin (a) * len, 0.5f + rng.nextFloat() * 0.6f);
            }
        }

        void drawPlate (Graphics& g, Rectangle<float> r)   // tabliczka MATEO na kremowym panelu
        {
            g.setColour (Colour (0xff1a1414));
            g.drawRect (r, 2.0f);
            g.drawRect (r.reduced (3.5f), 1.0f);
            drawMLogo (g, Rectangle<float> (r.getHeight() - 6.0f, r.getHeight() - 6.0f).withCentre ({ r.getX() + 24.0f, r.getCentreY() }));
            g.setFont (mateoFont (r.getHeight() * 0.80f, true).withExtraKerningFactor (0.10f));
            g.setColour (Colour (0xff1a1414));
            g.drawText ("MATEO", r.withTrimmedLeft (40.0f), Justification::centred, false);
        }
    }

    void render (Graphics& g, float s)
    {
        g.addTransform (AffineTransform::scale (s));
        Random rng (20261213);
        const float W = L::W, H = L::H;

        // ---- drewniana skrzynia ---------------------------------------------------------------------
        drawWood (g, { 0.0f, 0.0f, W, L::wood }, true, rng);
        drawWood (g, { 0.0f, H - L::wood, W, L::wood }, true, rng);
        drawWood (g, { 0.0f, 0.0f, L::wood, H }, false, rng);
        drawWood (g, { W - L::wood, 0.0f, L::wood, H }, false, rng);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.drawRect (Rectangle<float> (0.0f, 0.0f, W, H), 1.5f);
        g.drawRect (Rectangle<float> (L::wood - 1.0f, L::wood - 1.0f, W - 2.0f * L::wood + 2.0f, H - 2.0f * L::wood + 2.0f), 2.0f);
        for (auto corner : { Point<float> (0, 0), Point<float> (W, 0), Point<float> (0, H), Point<float> (W, H) })   // fugi narożników
        {
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawLine (corner.x, corner.y, corner.x + (corner.x > 0 ? -L::wood : L::wood), corner.y + (corner.y > 0 ? -L::wood : L::wood), 1.0f);
        }

        // ---- nagłówek ----------------------------------------------------------------------------------
        {
            const auto r = L::header();
            ColourGradient hg (Colour (0xff2b2426), 0.0f, r.getY(), Colour (0xff131011), 0.0f, r.getBottom(), false);
            g.setGradientFill (hg);
            g.fillRect (r);
            ColourGradient glow (Palette::redGlow.withAlpha (0.22f), 70.0f, r.getCentreY(), Palette::redGlow.withAlpha (0.0f), 380.0f, r.getCentreY(), true);
            g.setGradientFill (glow);
            g.fillRect (r);
            g.setColour (Palette::red.withAlpha (0.9f));
            g.fillRect (r.getX(), r.getBottom() - 2.0f, r.getWidth(), 2.0f);

            drawMLogo (g, { 34.0f, 29.0f, 46.0f, 46.0f });
            g.setColour (Colours::white);
            g.setFont (mateoFont (29.0f, true));
            g.drawText ("Mateo", Rectangle<float> (90.0f, 24.0f, 200.0f, 34.0f), Justification::centredLeft, false);
            g.setColour (Palette::redLight);
            g.setFont (mateoFont (12.5f, true).withExtraKerningFactor (0.36f));
            g.drawText ("TAPE PRO", Rectangle<float> (92.0f, 56.0f, 220.0f, 16.0f), Justification::centredLeft, false);

            g.setColour (Palette::textDim);
            g.setFont (mateoFont (11.0f, true).withExtraKerningFactor (0.15f));
            g.drawText ("PRESET", Rectangle<float> (520.0f, 40.0f, 66.0f, 24.0f), Justification::centredRight, false);
            g.setFont (mateoFont (10.5f));
            g.drawText ("2-CH TAPE  v1.0", Rectangle<float> (1128.0f, 26.0f, 46.0f, 14.0f).withX (1060.0f).withWidth (112.0f), Justification::centredRight, false);
        }

        // ---- mostek mierników (kość słoniowa + czarne moduły) ------------------------------------------
        {
            const auto br = L::bridge();
            ColourGradient iv (Colour (0xffece6d6), 0.0f, br.getY(), Colour (0xffd6cfbd), 0.0f, br.getBottom(), false);
            g.setGradientFill (iv);
            g.fillRect (br);
            Random dirt (77);
            for (int i = 0; i < 900; ++i)   // zabrudzenia i przetarcia na krawędziach
            {
                float x = br.getX() + dirt.nextFloat() * br.getWidth();
                float y = br.getY() + dirt.nextFloat() * br.getHeight();
                const bool edge = y < br.getY() + 9.0f || y > br.getBottom() - 9.0f || x < br.getX() + 9.0f || x > br.getRight() - 9.0f;
                if (! edge && dirt.nextFloat() > 0.25f) continue;
                g.setColour (Colour (0xff5a5044).withAlpha (0.05f + dirt.nextFloat() * (edge ? 0.25f : 0.08f)));
                const float sz = 0.6f + dirt.nextFloat() * (edge ? 2.6f : 1.2f);
                g.fillEllipse (x, y, sz, sz * (0.5f + dirt.nextFloat()));
            }
            g.setColour (Colour (0xff8f8676));
            g.drawRect (br.reduced (2.0f), 1.0f);

            for (int ch = 0; ch < 2; ++ch)
            {
                const auto m = L::module (ch);
                g.setColour (Colours::black.withAlpha (0.35f));
                g.fillRoundedRectangle (m.translated (0.0f, 2.0f), 4.0f);
                const int iw = (int) std::ceil (m.getWidth() * s), ih = (int) std::ceil (m.getHeight() * s);
                auto tex = makeCrinkle (iw, ih, Colour (0xff161616), Colour (0xff0c0c0c), 300u + (uint32) ch, 2.0f * s, 0.25f);
                {
                    Graphics::ScopedSaveState ss (g);
                    Path clip; clip.addRoundedRectangle (m, 4.0f);
                    g.reduceClipRegion (clip);
                    g.setOpacity (1.0f);
                g.drawImage (tex, m);
                }
                g.setColour (Colour (0xff6e6a62));
                g.drawRoundedRectangle (m.reduced (5.0f), 3.0f, 1.0f);
                g.setColour (Colours::black);
                g.drawRoundedRectangle (m, 4.0f, 1.2f);

                // podziałka między VU a pokrętłami
                g.setColour (Colour (0xff6e6a62));
                g.fillRect (m.getX() + 256.0f, m.getY() + 10.0f, 1.0f, m.getHeight() - 20.0f);

                // opisy
                const Colour txt (0xffdcd6ca);
                label (g, ch == 0 ? "LEFT" : "RIGHT", L::vuLabel (ch), 16.0f, txt, false, 0.06f);
                drawScrew (g, { L::vuLabel (ch).getCentreX(), m.getY() + 194.0f }, 5.0f, 0.6f + (float) ch);

                label (g, "RECORD",    Rectangle<float> (90.0f, 16.0f).withCentre ({ L::recCentre (ch).x, m.getY() + 22.0f }), 12.5f, txt, false);
                label (g, "REPRODUCE", Rectangle<float> (96.0f, 16.0f).withCentre ({ L::repCentre (ch).x - 4.0f, m.getY() + 22.0f }), 12.5f, txt, false);
                label (g, "MONITOR",   Rectangle<float> (80.0f, 16.0f).withCentre ({ L::monCentre (ch).x + 10.0f, m.getY() + 22.0f }), 12.5f, txt, false);
                label (g, "BIAS",      Rectangle<float> (60.0f, 14.0f).withCentre ({ L::biasCentre (ch).x, m.getY() + 148.0f }), 11.0f, txt, true);
            }
        }

        // ---- czerwony pokład (lakier crinkle) -------------------------------------------------------------
        const auto dk = L::deck();
        {
            const int iw = (int) std::ceil (dk.getWidth() * s), ih = (int) std::ceil (dk.getHeight() * s);
            auto tex = makeCrinkle (iw, ih, Colour (0xffa5161e), Colour (0xff5e0b11), 1234u, 2.6f * s, 0.30f);
            g.setOpacity (1.0f);
                g.drawImage (tex, dk);

            ColourGradient sheen (Colours::white.withAlpha (0.10f), dk.getX(), dk.getY(), Colours::white.withAlpha (0.0f), dk.getX() + 400.0f, dk.getY() + 300.0f, false);
            g.setGradientFill (sheen);
            g.fillRect (dk);
            ColourGradient shadow (Colours::black.withAlpha (0.55f), 0.0f, dk.getY(), Colours::black.withAlpha (0.0f), 0.0f, dk.getY() + 18.0f, false);
            g.setGradientFill (shadow);
            g.fillRect (dk.withHeight (18.0f));
            drawScratches (g, dk.reduced (20.0f), 60, 5u);
        }

        // ---- ścieżka taśmy -------------------------------------------------------------------------------
        {
            const auto cL = L::reelCentre (0), cR = L::reelCentre (1);
            const auto gL = L::guideCentre (0), gR = L::guideCentre (1);
            const float gr = L::guideR;

            Point<float> a1, a2, b1, b2, best1, best2;
            float bestScore = -1.0e9f;
            for (int pick : { -1, 1 })
                if (tangent (cL, L::packL, gL, gr, -1, pick, a1, a2))
                {
                    const float score = a1.x - a2.x;   // nawój: prawa strona, prowadnica: lewa
                    if (score > bestScore) { bestScore = score; best1 = a1; best2 = a2; }
                }
            const auto leftOnReel = best1, leftOnGuide = best2;

            bestScore = -1.0e9f;
            for (int pick : { -1, 1 })
                if (tangent (gR, gr, cR, L::packR, -1, pick, b1, b2))
                {
                    const float score = b1.x - b2.x;   // prowadnica: prawa strona, nawój: lewa
                    if (score > bestScore) { bestScore = score; best1 = b1; best2 = b2; }
                }
            const auto rightOnGuide = best1, rightOnReel = best2;

            Path tape;
            tape.startNewSubPath (leftOnReel);
            tape.lineTo (leftOnGuide);
            tape.addCentredArc (gL.x, gL.y, gr + 1.0f, gr + 1.0f, 0.0f, angleOf (gL, leftOnGuide) + MathConstants<float>::twoPi, MathConstants<float>::pi);
            tape.lineTo (gR.x, gR.y + gr + 1.0f);
            tape.addCentredArc (gR.x, gR.y, gr + 1.0f, gr + 1.0f, 0.0f, MathConstants<float>::pi, angleOf (gR, rightOnGuide));
            tape.lineTo (rightOnReel);

            g.setColour (Colours::black.withAlpha (0.35f));
            g.strokePath (tape, PathStrokeType (3.0f), AffineTransform::translation (2.0f, 3.0f));
            g.setColour (Colour (0xff3b2516));
            g.strokePath (tape, PathStrokeType (2.6f));
            g.setColour (Colour (0xff8a6a4e).withAlpha (0.6f));
            g.strokePath (tape, PathStrokeType (0.8f), AffineTransform::translation (0.0f, -0.6f));

            // prowadnice (rolki)
            for (auto c : { gL, gR })
            {
                for (int i = 0; i < 5; ++i)
                {
                    g.setColour (Colours::black.withAlpha (0.08f));
                    const float e = gr + 2.0f + (float) i;
                    g.fillEllipse (c.x - e + 3.0f, c.y - e + 5.0f, 2.0f * e, 2.0f * e);
                }
                fillAngularMetal (g, c, gr, 0.78f, 0.18f, Colour (0xfff2ead8));
                g.setColour (Colours::black.withAlpha (0.6f));
                g.drawEllipse (c.x - gr, c.y - gr, 2.0f * gr, 2.0f * gr, 1.2f);
                const float ir = gr * 0.55f;
                ColourGradient hub (Colour (0xff5a5a5e), c.x - ir, c.y - ir, Colour (0xff141416), c.x + ir, c.y + ir, false);
                g.setGradientFill (hub);
                g.fillEllipse (c.x - ir, c.y - ir, 2.0f * ir, 2.0f * ir);
                fillAngularMetal (g, c, gr * 0.24f, 0.75f, 0.2f);
                g.setColour (Colour (0xff1a1a1a));
                g.fillEllipse (c.x + gr * 0.25f, c.y - gr * 0.55f, gr * 0.18f, gr * 0.18f);
            }
        }

        // ---- osłona głowic (czarny crinkle), głowice, rolka dociskowa --------------------------------------
        {
            Path cover;
            cover.addRoundedRectangle (352.0f, 726.0f, 496.0f, 158.0f, 60.0f);
            g.setColour (Colours::black.withAlpha (0.45f));
            g.fillPath (cover, AffineTransform::translation (4.0f, 7.0f));
            const auto cb = cover.getBounds();
            auto tex = makeCrinkle ((int) std::ceil (cb.getWidth() * s), (int) std::ceil (cb.getHeight() * s),
                                    Colour (0xff1e1e1f), Colour (0xff0d0d0e), 555u, 2.0f * s, 0.35f);
            {
                Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (cover);
                g.setOpacity (1.0f);
                g.drawImage (tex, cb);
                ColourGradient top (Colours::white.withAlpha (0.10f), 0.0f, cb.getY(), Colours::white.withAlpha (0.0f), 0.0f, cb.getY() + 50.0f, false);
                g.setGradientFill (top);
                g.fillRect (cb);
                drawScratches (g, cb.reduced (30.0f, 20.0f), 25, 9u);
            }
            g.setColour (Colours::black);
            g.strokePath (cover, PathStrokeType (1.5f));

            // dolna jasna zakładka
            Path lip;
            lip.addRoundedRectangle (520.0f, 878.0f, 160.0f, 20.0f, 6.0f);
            ColourGradient lg (Colour (0xffd9d4ca), 0.0f, 878.0f, Colour (0xff9e988c), 0.0f, 898.0f, false);
            g.setGradientFill (lg);
            g.fillPath (lip);
            g.setColour (Colours::black.withAlpha (0.5f));
            g.strokePath (lip, PathStrokeType (1.0f));

            // głowice: kasująca, zapisująca (SYNC), odczytująca (REPRO)
            for (int i = 0; i < 3; ++i)
            {
                const float x = L::headX (i);
                auto shield = Rectangle<float> (x - 21.0f, 710.0f, 42.0f, 34.0f);
                g.setColour (Colours::black.withAlpha (0.5f));
                g.fillRoundedRectangle (shield.translated (2.0f, 3.0f), 4.0f);
                ColourGradient sh (Colour (0xff3c3c40), 0.0f, shield.getY(), Colour (0xff111113), 0.0f, shield.getBottom(), false);
                g.setGradientFill (sh);
                g.fillRoundedRectangle (shield, 4.0f);
                auto head = Rectangle<float> (x - 12.0f, 712.0f, 24.0f, 22.0f);
                ColourGradient hm (Colour (0xffe8e8ec), head.getX(), 0.0f, Colour (0xff6c6d72), head.getRight(), 0.0f, false);
                hm.addColour (0.45, Colour (0xffffffff));
                g.setGradientFill (hm);
                g.fillRoundedRectangle (head, 3.0f);
                g.setColour (Colour (0xff222222));
                g.drawLine (x, head.getY() + 1.0f, x, head.getBottom() - 2.0f, 0.8f);   // szczelina głowicy
                g.setColour (Colours::black.withAlpha (0.5f));
                g.drawRoundedRectangle (head, 3.0f, 0.8f);
            }

            // taśma przechodzi po czołach głowic
            g.setColour (Colour (0xff3b2516));
            g.drawLine (380.0f, 716.0f + 0.0f, 820.0f, 716.0f, 2.6f);

            // wałek przesuwu
            const Point<float> cap (722.0f, 724.0f);
            fillAngularMetal (g, cap, 6.0f, 0.8f, 0.2f);
            g.setColour (Colours::black.withAlpha (0.6f));
            g.drawEllipse (cap.x - 6.0f, cap.y - 6.0f, 12.0f, 12.0f, 0.8f);

            // rolka dociskowa
            const Point<float> pr (774.0f, 804.0f);
            const float rr = 44.0f;
            for (int i = 0; i < 6; ++i)
            {
                g.setColour (Colours::black.withAlpha (0.09f));
                const float e = rr + (float) i * 1.5f;
                g.fillEllipse (pr.x - e + 4.0f, pr.y - e + 7.0f, 2.0f * e, 2.0f * e);
            }
            ColourGradient wheel (Colour (0xffe2e0dc), pr.x - rr * 0.6f, pr.y - rr * 0.7f, Colour (0xff8d8b86), pr.x + rr * 0.6f, pr.y + rr * 0.8f, true);
            g.setGradientFill (wheel);
            g.fillEllipse (pr.x - rr, pr.y - rr, 2.0f * rr, 2.0f * rr);
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawEllipse (pr.x - rr, pr.y - rr, 2.0f * rr, 2.0f * rr, 1.2f);
            g.setColour (Colours::white.withAlpha (0.35f));
            g.drawEllipse (pr.x - rr * 0.82f, pr.y - rr * 0.82f, rr * 1.64f, rr * 1.64f, 0.8f);
            const float kr = rr * 0.48f;
            g.setColour (Colours::black.withAlpha (0.3f));
            g.fillEllipse (pr.x - kr + 2.0f, pr.y - kr + 3.0f, 2.0f * kr, 2.0f * kr);
            ColourGradient knob (Colour (0xfff2f1ee), pr.x - kr * 0.5f, pr.y - kr * 0.6f, Colour (0xffa9a7a2), pr.x + kr * 0.6f, pr.y + kr * 0.7f, true);
            g.setGradientFill (knob);
            g.fillEllipse (pr.x - kr, pr.y - kr, 2.0f * kr, 2.0f * kr);
            for (int i = 0; i < 28; ++i)
            {
                const float a = (float) i * MathConstants<float>::twoPi / 28.0f;
                g.setColour (Colours::black.withAlpha (0.12f));
                g.drawLine (pr.x + std::sin (a) * kr * 0.8f, pr.y - std::cos (a) * kr * 0.8f, pr.x + std::sin (a) * kr, pr.y - std::cos (a) * kr, 1.0f);
            }
        }

        // ---- płyta transportu -----------------------------------------------------------------------------
        {
            const auto tp = L::transportPlate();
            Path plate;
            plate.addRoundedRectangle (tp, 8.0f);
            g.setColour (Colours::black.withAlpha (0.45f));
            g.fillPath (plate, AffineTransform::translation (3.0f, 5.0f));
            auto tex = makeCrinkle ((int) std::ceil (tp.getWidth() * s), (int) std::ceil (tp.getHeight() * s),
                                    Colour (0xff1c1c1d), Colour (0xff0e0e0f), 777u, 2.0f * s, 0.3f);
            {
                Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (plate);
                g.setOpacity (1.0f);
                g.drawImage (tex, tp);
            }
            g.setColour (Colours::black);
            g.strokePath (plate, PathStrokeType (1.2f));
            g.setColour (Colours::white.withAlpha (0.10f));
            g.drawRoundedRectangle (tp.reduced (1.5f), 7.0f, 0.8f);

            const Colour txt (0xffe4ded2);
            label (g, "ON",    { 452.0f, 659.0f, 50.0f, 14.0f }, 11.0f, txt);
            label (g, "POWER", { 450.0f, 675.0f, 54.0f, 14.0f }, 11.0f, txt);
            label (g, "OFF",   { 452.0f, 691.0f, 50.0f, 14.0f }, 11.0f, txt);
            label (g, "IPS",   Rectangle<float> (40.0f, 12.0f).withCentre ({ L::speedCentre().x, 704.0f }), 9.5f, txt);
        }

        // ---- kremowe panele -----------------------------------------------------------------------------
        auto cream = [&] (Rectangle<float> r, uint32 seed)
        {
            g.setColour (Colours::black.withAlpha (0.45f));
            g.fillRect (r.translated (3.0f, 5.0f));
            ColourGradient cg (Colour (0xffeae5d9), 0.0f, r.getY(), Colour (0xffd3cdbf), 0.0f, r.getBottom(), false);
            g.setGradientFill (cg);
            g.fillRect (r);
            Random d ((int64) seed);
            for (int i = 0; i < 260; ++i)
            {
                g.setColour (Colour (0xff6a6050).withAlpha (0.03f + d.nextFloat() * 0.07f));
                const float sz = 0.6f + d.nextFloat() * 1.6f;
                g.fillEllipse (r.getX() + d.nextFloat() * r.getWidth(), r.getY() + d.nextFloat() * r.getHeight(), sz, sz);
            }
            g.setColour (Colour (0xff6d675c));
            g.drawRect (r, 1.5f);
            g.setColour (Colours::white.withAlpha (0.5f));
            g.drawLine (r.getX() + 2.0f, r.getY() + 2.0f, r.getRight() - 2.0f, r.getY() + 2.0f, 1.0f);
        };

        {
            const auto lp = L::leftPanel();
            cream (lp, 41u);
            drawPlate (g, { lp.getX() + 16.0f, lp.getY() + 8.0f, lp.getWidth() - 32.0f, 30.0f });
            auto bar = Rectangle<float> (lp.getX() + 14.0f, lp.getY() + 102.0f, lp.getWidth() - 28.0f, 15.0f);
            g.setColour (Colour (0xff141010));
            g.fillRect (bar);
            label (g, "EMPHASIS EQ", bar, 11.0f, Colour (0xffeee8dc), true, 0.12f);
        }
        {
            const auto rp = L::rightPanel();
            cream (rp, 42u);
            const auto ga = L::gridArea();
            const char* heads[] = { "TAPE", "CAL", "HEAD" };
            for (int i = 0; i < 3; ++i)
                label (g, heads[i], { ga.getX() + L::gridColX[i], rp.getY() + 7.0f, L::gridColW[i], 16.0f }, 12.0f, Colour (0xff1a1414), true, 0.12f);
            g.setColour (Colour (0xff121010));
            g.fillRoundedRectangle (ga.expanded (5.0f), 5.0f);
            g.setColour (Colours::white.withAlpha (0.3f));
            g.drawRoundedRectangle (ga.expanded (5.0f).translated (0.0f, 1.0f), 5.0f, 0.8f);
        }

        // ---- pasek AI -----------------------------------------------------------------------------------
        {
            const auto ai = L::aiStrip();
            ColourGradient ag (Colour (0xff221b1c), 0.0f, ai.getY(), Colour (0xff0f0b0c), 0.0f, ai.getBottom(), false);
            g.setGradientFill (ag);
            g.fillRect (ai);
            ColourGradient glow (Palette::redGlow.withAlpha (0.14f), 200.0f, ai.getCentreY(), Palette::redGlow.withAlpha (0.0f), 560.0f, ai.getCentreY(), true);
            g.setGradientFill (glow);
            g.fillRect (ai);
            g.setColour (Palette::red.withAlpha (0.7f));
            g.fillRect (ai.getX(), ai.getY(), ai.getWidth(), 1.5f);

            Path spark;
            const Point<float> sc (52.0f, 928.0f);
            const float sr = 8.0f;
            spark.startNewSubPath (sc.x, sc.y - sr);
            spark.quadraticTo (sc.x + sr * 0.16f, sc.y - sr * 0.16f, sc.x + sr, sc.y);
            spark.quadraticTo (sc.x + sr * 0.16f, sc.y + sr * 0.16f, sc.x, sc.y + sr);
            spark.quadraticTo (sc.x - sr * 0.16f, sc.y + sr * 0.16f, sc.x - sr, sc.y);
            spark.quadraticTo (sc.x - sr * 0.16f, sc.y - sr * 0.16f, sc.x, sc.y - sr);
            spark.closeSubPath();
            g.setColour (Palette::redGlow);
            g.fillPath (spark);
            g.setFont (mateoFont (14.0f, true).withExtraKerningFactor (0.18f));
            g.drawText ("AI TAPE ASSIST", Rectangle<float> (66.0f, 918.0f, 300.0f, 20.0f), Justification::centredLeft, false);

            g.setColour (Palette::textDim);
            g.setFont (mateoFont (10.5f, true).withExtraKerningFactor (0.15f));
            g.drawText ("TARGET",    Rectangle<float> (44.0f, 943.0f, 150.0f, 13.0f), Justification::centredLeft, false);
            g.drawText ("CHARACTER", Rectangle<float> (224.0f, 943.0f, 150.0f, 13.0f), Justification::centredLeft, false);

            auto inset = Rectangle<float> (568.0f, 920.0f, 596.0f, 88.0f);
            g.setColour (Colours::white.withAlpha (0.05f));
            g.fillRoundedRectangle (inset.translated (0.0f, 1.0f), 6.0f);
            g.setColour (Colour (0xff0a0808));
            g.fillRoundedRectangle (inset, 6.0f);
            g.setColour (Palette::redDeep.withAlpha (0.7f));
            g.drawRoundedRectangle (inset, 6.0f, 1.0f);
        }
    }
}
