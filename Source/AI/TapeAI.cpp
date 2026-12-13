#include "TapeAI.h"
#include "DSP/TapeEngine.h"
#include <algorithm>
#include <cmath>

namespace mtp
{
    namespace
    {
        struct Reference { float high, low; };

        //                                   >4 kHz   <150 Hz
        const Reference refs[TapeAI::numTargets] = {
            /* Lead Vocal     */ { 0.10f, 0.03f },
            /* Backing Vocals */ { 0.12f, 0.02f },
            /* Vocal Bus      */ { 0.10f, 0.04f },
            /* Drums          */ { 0.15f, 0.30f },
            /* Bass           */ { 0.02f, 0.60f },
            /* Guitars / Keys */ { 0.08f, 0.12f },
            /* Mix Bus        */ { 0.08f, 0.28f },
            /* Mastering      */ { 0.08f, 0.28f },
        };

        // docelowa kompresja taśmy na głośnych fragmentach (dB)
        const float satTarget[TapeAI::numCharacters] = { 0.4f, 1.2f, 2.8f, 4.5f };

        juce::String num (float v, int d = 1) { return juce::String (v, d); }

        EngineParams toEngine (const TapeSettings& s, float recordKnob)
        {
            EngineParams p;
            p.speed = s.speed; p.tape = s.tape; p.cal = s.cal; p.head = s.head; p.emph = s.emph;
            p.autoLevel = false; p.noise = false; p.power = true; p.wear = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
            {
                p.ch[ch].monitor = monRepro;
                p.ch[ch].recDb   = recKnobToDb (recordKnob);
                p.ch[ch].repDb   = 0.0f;
                p.ch[ch].bias    = s.ch[0].bias;
            }
            return p;
        }

        // mediana (dB) stosunku wyjście / (wejście * wzmocnienie liniowe) na głośnych fragmentach
        float loudGainDb (const AnalysisResult& r, const TapeSettings& s, float recordKnob)
        {
            const size_t n = std::min (r.left.size(), r.right.size());
            const int chunk = std::max (64, (int) (r.sampleRate * 0.01));
            const size_t skip = (size_t) (0.3 * r.sampleRate);
            if (n < skip + (size_t) chunk * 20)
                return 0.0f;

            TapeEngine eng;
            eng.prepare (r.sampleRate, 2);
            eng.setModulationEnabled (false);
            const auto p = toEngine (s, recordKnob);
            const int delay = (int) std::round (TapeEngine::kBaseDelay * r.sampleRate);

            std::vector<float> L (r.left.begin(), r.left.begin() + (std::ptrdiff_t) n);
            std::vector<float> R (r.right.begin(), r.right.begin() + (std::ptrdiff_t) n);
            for (size_t pos = 0; pos < n; pos += 512)
            {
                float* d[2] = { L.data() + pos, R.data() + pos };
                eng.process (d, 2, (int) std::min ((size_t) 512, n - pos), p);
            }

            // energia w oknach 10 ms (wyjście przesunięte o stałe opóźnienie taśmy)
            struct Chunk { double in, out; };
            std::vector<Chunk> chunks;
            for (size_t pos = skip; pos + (size_t) chunk + (size_t) delay < n; pos += (size_t) chunk)
            {
                double ei = 0.0, eo = 0.0;
                for (int i = 0; i < chunk; ++i)
                {
                    const size_t a = pos + (size_t) i, b = a + (size_t) delay;
                    ei += (double) r.left[a] * r.left[a] + (double) r.right[a] * r.right[a];
                    eo += (double) L[b] * L[b] + (double) R[b] * R[b];
                }
                chunks.push_back ({ ei, eo });
            }
            if (chunks.size() < 8)
                return 0.0f;

            std::vector<double> sorted;
            for (auto& c : chunks) sorted.push_back (c.in);
            std::sort (sorted.begin(), sorted.end());
            const double loudThreshold = sorted[(size_t) ((double) sorted.size() * 0.75)];

            const double g2 = std::pow (10.0, recKnobToDb (recordKnob) / 10.0);
            std::vector<float> ratios;
            for (auto& c : chunks)
                if (c.in >= loudThreshold && c.in > 1.0e-9)
                    ratios.push_back ((float) (10.0 * std::log10 (std::max (c.out, 1.0e-15) / (c.in * g2))));

            if (ratios.empty())
                return 0.0f;
            std::sort (ratios.begin(), ratios.end());
            return ratios[ratios.size() / 2];
        }
    }

    juce::StringArray TapeAI::targetNames()
    {
        return { "Lead Vocal", "Backing Vocals", "Vocal Bus", "Drums", "Bass", "Guitars / Keys", "Mix Bus", "Mastering" };
    }

    juce::StringArray TapeAI::characterNames()
    {
        return { "Clean", "Warm", "Saturated", "Lo-Fi" };
    }

    float TapeAI::measureSaturation (const AnalysisResult& r, const TapeSettings& s, float recordKnob)
    {
        return loudGainDb (r, s, 0.0f) - loudGainDb (r, s, recordKnob);
    }

    TapeAI::Suggestion TapeAI::suggest (const AnalysisResult& r, int target, int character)
    {
        target    = juce::jlimit (0, (int) numTargets - 1, target);
        character = juce::jlimit (0, (int) numCharacters - 1, character);

        const auto& ref = refs[target];
        const float bDev = 10.0f * std::log10 ((r.highRatio + 1.0e-4f) / ref.high);   // + = za jasno
        const float lDev = 10.0f * std::log10 ((r.lowRatio  + 1.0e-4f) / ref.low);    // + = za dużo dołu

        TapeSettings s;
        juce::StringArray why;

        // ---- taśma -------------------------------------------------------------------
        switch (character)
        {
            case clean:     s.tape = bDev > 2.0f ? 1 : 3; break;
            case warm:      s.tape = bDev > 1.5f ? 5 : (lDev < -2.0f ? 0 : 1); break;
            case saturated: s.tape = bDev > 1.5f ? 0 : (bDev < -2.0f ? 4 : 1); break;
            default:        s.tape = bDev < -1.0f ? 4 : 0; break;
        }

        // ---- prędkość ------------------------------------------------------------------
        if (character == clean) s.speed = lDev < -3.0f ? ips15 : ips30;
        else                    s.speed = (lDev > 3.0f && character != lofi) ? ips30 : ips15;

        // ---- emfaza, głowica, kalibracja ------------------------------------------
        s.emph = bDev < -2.0f ? emphCCIR : emphNAB;
        const bool lowEnd = target == bass || target == drums;
        switch (character)
        {
            case clean:     s.head = head1;  s.cal = target == mastering ? 0 : 1; break;
            case warm:      s.head = lowEnd ? head1 : head12; s.cal = 1; break;
            case saturated: s.head = head12; s.cal = 2; break;
            default:        s.head = head14; s.cal = 3; break;
        }

        // ---- bias koryguje barwę -------------------------------------------------------
        const float bias = std::round (juce::jlimit (-2.0f, 2.0f, 0.5f * bDev) * 10.0f) / 10.0f;

        const int monitor = character == lofi ? monSync : monRepro;
        s.noise = character == lofi;
        s.wear  = character == lofi ? 5.0f : 0.0f;
        s.link  = true;
        s.autoLevel = true;
        for (auto& c : s.ch)
        {
            c.monitor = monitor; c.bias = bias; c.repro = kRepCal; c.meterOut = true;
        }

        // ---- opis decyzji o barwie ----------------------------------------------------
        if (bDev > 1.5f)       why.add (PL ("materiał jaśniejszy od wzorca (+") + num (bDev) + PL (" dB góry) → ciemniejsza taśma i over-bias"));
        else if (bDev < -1.5f) why.add (PL ("materiał ciemniejszy od wzorca (") + num (bDev) + PL (" dB góry) → jaśniejsza taśma, under-bias")
                                        + (s.emph == emphCCIR ? PL (", CCIR") : juce::String()));
        else                   why.add (PL ("balans góry blisko wzorca → neutralny bias"));

        if (lDev < -3.0f)      why.add (PL ("mało dołu → 15 IPS (head bump ok. 50 Hz) dociąża brzmienie"));
        else if (lDev > 3.0f && s.speed == ips30) why.add (PL ("dużo dołu → 30 IPS, head bump wyżej, bez dudnienia"));
        else                   why.add (s.speed == ips15 ? PL ("15 IPS: więcej ciepła i charakteru") : PL ("30 IPS: większa precyzja i czystość"));

        if (monitor == monSync) why.add (PL ("Lo-Fi: odsłuch SYNC - węższe, ziarniste brzmienie, szum i zużycie taśmy"));

        // ---- wysterowanie: symulacja i bisekcja ---------------------------------------
        const float goal = satTarget[character];
        const float g0 = loudGainDb (r, s, 0.0f);
        auto satAt = [&] (float k) { return g0 - loudGainDb (r, s, k); };

        float rec = kRecCal;
        float achieved = 0.0f;
        bool tooQuiet = false;

        if (! r.left.empty())
        {
            const float atMax = satAt (10.0f);
            if (atMax < goal)
            {
                rec = 10.0f; achieved = atMax; tooQuiet = true;
            }
            else
            {
                float lo = 0.0f, hi = 10.0f;
                for (int it = 0; it < 8; ++it)
                {
                    const float mid = 0.5f * (lo + hi);
                    if (satAt (mid) < goal) lo = mid; else hi = mid;
                }
                rec = std::round ((lo + hi) * 0.5f * 10.0f) / 10.0f;
                achieved = satAt (rec);
            }
        }

        const bool uncal = std::abs (bias) >= 0.1f || std::abs (rec - kRecCal) >= 0.1f;
        for (auto& c : s.ch)
        {
            c.uncal  = uncal;
            c.record = uncal ? rec : kRecCal;
            if (! uncal) c.bias = 0.0f;
        }

        why.add (PL ("RECORD dobrany symulacją na nagranym fragmencie: ") + num (achieved) + PL (" dB nasycenia na głośnych miejscach, Auto-Level trzyma głośność"));

        // ---- tekst -------------------------------------------------------------------
        const auto& tt = tapeType (s.tape);
        juce::String text;
        text << PL ("Analiza ") << num (r.seconds) << PL (" s:  RMS ") << num (r.loudRmsDb) << PL (" dBFS,  crest ") << num (r.crestDb)
             << PL (" dB,  dół ") << juce::String (juce::roundToInt (r.lowRatio * 100.0f)) << PL ("%,  góra ")
             << juce::String (juce::roundToInt (r.highRatio * 100.0f)) << PL ("%,  stereo ") << juce::String (juce::roundToInt (r.stereoWidth * 100.0f)) << "%\n";
        text << PL ("Cel: ") << targetNames()[target] << " / " << characterNames()[character]
             << PL ("  →  ok. ") << num (goal) << PL (" dB nasycenia taśmy\n");
        text << PL ("Ustawienia: ") << tt.name << ",  " << speedNames()[s.speed] << ",  " << emphNames()[s.emph]
             << ",  CAL " << calNames()[s.cal] << ",  " << PL ("głowica ") << headNames()[s.head]
             << ",  RECORD " << num (s.ch[0].record) << ",  BIAS " << (s.ch[0].bias > 0 ? "+" : "") << num (s.ch[0].bias)
             << ",  " << monitorNames()[monitor] << (s.noise ? ",  NOISE" : "") << (s.wear > 0 ? ",  WEAR " + num (s.wear, 0) : juce::String()) << "\n";
        for (auto& w : why)
            text << PL ("• ") << w << "\n";
        if (tooQuiet)
            text << PL ("UWAGA: sygnał cichy - nawet RECORD 10 nie daje docelowego nasycenia. Podnieś poziom przed wtyczką.\n");
        if (r.loudRmsDb < -45.0f)
            text << PL ("UWAGA: bardzo mało sygnału w analizie - wynik może być niedokładny.\n");
        text << PL ("Taśma: ") << PL (tt.description) << ".";

        Suggestion out;
        out.settings     = s;
        out.name         = PL ("AI · ") + targetNames()[target] + PL (" · ") + characterNames()[character];
        out.explanation  = text;
        out.saturationDb = achieved;
        return out;
    }
}
