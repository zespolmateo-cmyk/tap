#include "TapeEngine.h"

namespace mtp
{
    namespace
    {
        constexpr float kSyncGrit = 1.8f;
        inline float dbToGain (float db) noexcept { return std::exp (db * 0.11512925f); }
        constexpr double twoPi = 6.283185307179586;
    }

    void TapeEngine::prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        channels = juce::jlimit (1, 2, numChannels);
        baseDelaySamples = (int) std::round (kBaseDelay * fs);

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& c = chan[ch];
            c.dry .prepare ((int) (0.010 * fs) + 16);
            c.tape.prepare ((int) (0.010 * fs) + 16);
            c.recDb.reset (fs, 0.03);
            c.repDb.reset (fs, 0.03);
            c.wIn.reset (fs, 0.025);
            c.wSync.reset (fs, 0.025);
            c.wRepro.reset (fs, 0.025);
            c.rng = 0x9E3779B9u + (juce::uint32) ch * 7919u;
        }

        powerS.reset (fs, 0.02);
        key = FilterKey();
        reset();
    }

    void TapeEngine::reset()
    {
        for (auto& c : chan)
        {
            for (auto* b : { &c.preHF, &c.preLF, &c.biasShelf, &c.dcBlock, &c.deHF, &c.deLF,
                             &c.rHP, &c.rBump, &c.rDip, &c.rLP, &c.rToneLo, &c.rToneHi, &c.rWear,
                             &c.sHP, &c.sBump, &c.sLP1, &c.sLP2, &c.sWear, &c.nHP, &c.nShelf, &c.xLP })
                b->reset();
            c.dry.reset();
            c.tape.reset();
            c.inPow = c.outPow = 0.0;
            c.autoGain = 1.0f;
        }
        dropLen = 0;
        primed = false;
    }

    void TapeEngine::updateFilters (const EngineParams& p)
    {
        FilterKey k;
        k.speed = p.speed; k.tape = p.tape; k.cal = p.cal; k.head = p.head; k.emph = p.emph;
        k.bias[0] = p.ch[0].bias; k.bias[1] = p.ch[1].bias; k.wear = p.wear;
        if (k == key)
            return;
        key = k;

        const auto& t   = tapeType (p.tape);
        const bool  s15 = p.speed == ips15;
        const bool  nab = p.emph == emphNAB;
        const int   hd  = juce::jlimit (0, 2, p.head);
        const float calDb = kCalDb[juce::jlimit (0, 3, p.cal)];
        const float wear  = juce::jlimit (0.0f, 10.0f, p.wear);

        // poziom: 0 VU (-18 dBFS) -> strumień na taśmie; nasycenie zaczyna się przy |u| ~ 1
        const float headroom = t.headroomDb + (s15 ? 0.0f : 1.0f);
        k0 = dbToGain (18.0f + calDb - headroom);
        invK0 = 1.0f / k0;
        softness = t.softness;

        // emfaza zapisu / korekcja odczytu (NAB / CCIR, przy 30 IPS - AES)
        double fcHF, eHF;
        if (! s15)  { fcHF = 9000.0; eHF = 6.0; }
        else if (nab) { fcHF = 3200.0; eHF = 8.0; }
        else        { fcHF = 4500.0; eHF = 7.0; }

        static constexpr double headF[] = { 1.10, 1.00, 0.92 };
        static constexpr double bumpG[] = { 1.2, 1.6, 2.0 };
        static constexpr float  headNoise[] = { 3.0f, 0.0f, -4.0f };

        const double fb   = (s15 ? 48.0 : 95.0) * headF[hd];
        const double bump = bumpG[hd] + t.lowDb;
        const double toneLo = (nab ? 0.5 : -0.3) + 0.5 * t.lowDb;
        const double toneHi = t.hfDb + (nab ? -0.3 : 0.4) + (s15 ? -0.6 : 0.6);
        const double syncLP = s15 ? 9500.0 : 13500.0;

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& c = chan[ch];
            const float b = juce::jlimit (-3.0f, 3.0f, p.ch[ch].bias);

            c.preHF.setHighShelf (fs, fcHF, 0.6, eHF);
            c.deHF .setHighShelf (fs, fcHF, 0.6, -eHF);
            if (nab) { c.preLF.setLowShelf (fs, 50.0, 0.6, -4.0); c.deLF.setLowShelf (fs, 50.0, 0.6, 4.0); }
            else     { c.preLF.setIdentity(); c.deLF.setIdentity(); }

            // BIAS: niedobór = jaśniej i więcej zniekształceń, nadmiar = ciemniej i czyściej
            c.biasShelf.setHighShelf (fs, s15 ? 8000.0 : 13000.0, 0.6, -1.5 * b);
            c.biasDrive  = dbToGain (-0.6f * b);
            c.asym       = t.asym + juce::jmax (0.0f, -b) * 0.02f;
            c.asymOffset = saturate (c.asym, softness);
            c.dcBlock.setHighPass (fs, 5.0, 0.707);

            // głowica REPRO - pełne pasmo, head bump
            c.rHP    .setHighPass  (fs, s15 ? 22.0 : 35.0, 0.7);
            c.rBump  .setPeak      (fs, fb, 1.1, bump);
            c.rDip   .setPeak      (fs, fb * 2.3, 1.4, -0.7);
            c.rLP    .setLowPass   (fs, s15 ? 21000.0 : 28000.0, 0.6);
            c.rToneLo.setLowShelf  (fs, 80.0, 0.7, toneLo);
            c.rToneHi.setHighShelf (fs, 12000.0, 0.7, toneHi);
            c.rWear  .setHighShelf (fs, 7000.0, 0.6, -0.6 * wear);

            // głowica SYNC (zapisująca) - węższe pasmo, mniej dołu
            c.sHP  .setHighPass (fs, 45.0, 0.7);
            c.sBump.setPeak     (fs, fb, 1.1, 0.4 * bump);
            c.sLP1 .setLowPass  (fs, syncLP, 0.7);
            c.sLP2 .setLowPass  (fs, syncLP * 1.5, 0.5);
            c.sWear.setHighShelf (fs, 7000.0, 0.6, -0.6 * wear);

            c.nHP   .setHighPass  (fs, 300.0, 0.7);
            c.nShelf.setHighShelf (fs, 5000.0, 0.7, 5.0);
            c.xLP   .setLowPass   (fs, 1200.0, 0.7);
        }

        const float hissDbfs = -18.0f + t.hissDb + (s15 ? 0.0f : -3.0f) + headNoise[hd] - calDb + 0.6f * wear;
        noiseGain  = dbToGain (hissDbfs) / 0.577f * 0.8f;
        xtalkSync  = dbToGain (-24.0f + (hd == head14 ? 3.0f : (hd == head1 ? -3.0f : 0.0f)));
        xtalkRepro = dbToGain (-46.0f + (hd == head14 ? 3.0f : (hd == head1 ? -3.0f : 0.0f)));

        wowDepth       = (s15 ? 0.0003f : 0.0002f) + wear * 0.00035f;
        flutterDepth   = (s15 ? 0.00025f : 0.00015f) + wear * 0.00012f;
        scrapeDepth    = 0.00005f + wear * 0.00003f;
        azimuthSamples = (float) (wear * 3.0e-6 * fs);
        dropRate       = wear > 0.0f ? 0.02f * std::pow (wear, 1.6f) : 0.0f;
    }

    void TapeEngine::process (float* const* data, int numChannels, int numSamples, const EngineParams& p) noexcept
    {
        const int nCh = juce::jmin (numChannels, channels, 2);
        if (nCh <= 0 || numSamples <= 0)
            return;

        updateFilters (p);

        for (int ch = 0; ch < nCh; ++ch)
        {
            auto& c = chan[ch];
            const auto& e = p.ch[ch];
            c.recDb.setTargetValue (e.recDb);
            c.repDb.setTargetValue (e.repDb);
            c.wIn   .setTargetValue (e.monitor == monInput ? 1.0f : 0.0f);
            c.wSync .setTargetValue (e.monitor == monSync  ? 1.0f : 0.0f);
            c.wRepro.setTargetValue (e.monitor == monRepro ? 1.0f : 0.0f);
            if (! primed)
            {
                c.recDb.setCurrentAndTargetValue (e.recDb);
                c.repDb.setCurrentAndTargetValue (e.repDb);
                c.wIn.setCurrentAndTargetValue    (e.monitor == monInput ? 1.0f : 0.0f);
                c.wSync.setCurrentAndTargetValue  (e.monitor == monSync  ? 1.0f : 0.0f);
                c.wRepro.setCurrentAndTargetValue (e.monitor == monRepro ? 1.0f : 0.0f);
            }
        }
        powerS.setTargetValue (p.power ? 1.0f : 0.0f);
        if (! primed)
            powerS.setCurrentAndTargetValue (p.power ? 1.0f : 0.0f);
        primed = true;

        const double invFs = 1.0 / fs;
        const float  aPow  = (float) (1.0 - std::exp (-1.0 / (1.2 * fs)));
        const float  aGain = (float) (1.0 - std::exp (-1.0 / (0.05 * fs)));
        const float  cScrape = (float) (1.0 - std::exp (-twoPi * 40.0 / fs));
        const float  wearAmt = juce::jlimit (0.0f, 10.0f, p.wear);

        const float aW1 = (float) (wowDepth / (twoPi * 0.55));
        const float aW2 = (float) (0.5 * wowDepth / (twoPi * 1.37));
        const float aF1 = (float) (flutterDepth / (twoPi * 8.3));
        const float aF2 = (float) (0.4 * flutterDepth / (twoPi * 12.9));
        const float aSc = (float) (3.0 * scrapeDepth / (twoPi * 40.0));

        for (int n = 0; n < numSamples; ++n)
        {
            // ---- wow & flutter (wspólna taśma) ---------------------------------------
            drift = juce::jlimit (-1.0f, 1.0f, drift * 0.99999f + randUniform (modRng) * 0.0004f);
            phW1 += 0.55 * (1.0 + 0.15 * drift) * invFs;  if (phW1 >= 1.0) phW1 -= 1.0;
            phW2 += 1.37 * invFs;                          if (phW2 >= 1.0) phW2 -= 1.0;
            phF1 += 8.3  * invFs;                          if (phF1 >= 1.0) phF1 -= 1.0;
            phF2 += 12.9 * invFs;                          if (phF2 >= 1.0) phF2 -= 1.0;
            scrapeLP += cScrape * (randUniform (modRng) - scrapeLP);

            const float modSec = ! modulationOn ? 0.0f : aW1 * (float) std::sin (twoPi * phW1) + aW2 * (float) std::sin (twoPi * phW2)
                               + aF1 * (float) std::sin (twoPi * phF1) + aF2 * (float) std::sin (twoPi * phF2)
                               + aSc * scrapeLP;

            // ---- zaniki przy zużytej taśmie ----------------------------------------------
            float dropGain = 1.0f;
            if (dropLen > 0)
            {
                const float ph = (float) dropPos / (float) dropLen;
                dropGain = 1.0f - (1.0f - dbToGain (dropDepth)) * 0.5f * (1.0f - std::cos ((float) twoPi * ph));
                if (++dropPos >= dropLen) dropLen = 0;
            }
            else if (modulationOn && dropRate > 0.0f && (randUniform (modRng) + 1.0f) * 0.5f < dropRate * (float) invFs)
            {
                const float r1 = (randUniform (modRng) + 1.0f) * 0.5f;
                const float r2 = (randUniform (modRng) + 1.0f) * 0.5f;
                dropLen   = juce::jmax (8, (int) ((0.015 + 0.075 * r1) * fs));
                dropPos   = 0;
                dropDepth = -(1.5f + r2 * wearAmt * 0.8f);
            }

            const float pw = powerS.getNextValue();

            // ---- zapis na taśmę -----------------------------------------------------------
            float tapeSig[2] = { 0.0f, 0.0f }, recG[2] = { 1.0f, 1.0f };
            for (int ch = 0; ch < nCh; ++ch)
            {
                auto& c = chan[ch];
                const float x = data[ch][n];
                c.dry.push (x);

                recG[ch] = dbToGain (c.recDb.getNextValue());
                float u = x * k0 * recG[ch] * c.biasDrive;
                u = c.biasShelf.process (c.preLF.process (c.preHF.process (u)));

                float s = saturate (u + c.asym, softness) - c.asymOffset;
                s = c.dcBlock.process (s);
                s = c.deLF.process (c.deHF.process (s));

                c.tape.push (s * invK0 / c.biasDrive * dropGain);
                const double d = (double) baseDelaySamples + (double) modSec * fs + (ch == 1 ? azimuthSamples : 0.0f);
                tapeSig[ch] = c.tape.read (d);
            }

            // ---- odczyt: SYNC / REPRO / INPUT --------------------------------------------
            for (int ch = 0; ch < nCh; ++ch)
            {
                auto& c = chan[ch];
                const float xl = c.xLP.process (nCh > 1 ? tapeSig[1 - ch] : 0.0f);
                const float ts = tapeSig[ch];

                float r = ts + xtalkRepro * xl;
                r = c.rHP.process (r);
                r = c.rBump.process (r);
                r = c.rDip.process (r);
                r = c.rLP.process (r);
                r = c.rToneLo.process (r);
                r = c.rToneHi.process (r);
                r = c.rWear.process (r);

                float sy = ts + xtalkSync * xl;
                sy = c.sHP.process (sy);
                sy = c.sBump.process (sy);
                sy = c.sLP1.process (sy);
                sy = c.sLP2.process (sy);
                sy = c.sWear.process (sy);
                sy += 0.5f * (std::tanh (sy * kSyncGrit) / kSyncGrit - sy);

                if (p.noise)
                {
                    const float nz = c.nShelf.process (c.nHP.process (randUniform (c.rng))) * noiseGain;
                    r  += nz;
                    sy += nz * 1.6f;
                }

                const float x = c.dry.tap (baseDelaySamples);

                // Auto-Level: kompensacja poziomu zapisu i strat nasycenia
                float target = 1.0f;
                if (p.autoLevel)
                {
                    const float stat = 1.0f / recG[ch];
                    const float rs = r * stat;
                    c.inPow  += aPow * ((double) x * x - c.inPow);
                    c.outPow += aPow * ((double) rs * rs - c.outPow);
                    float dyn = 1.0f;
                    if (c.inPow > 1.0e-8 && c.outPow > 1.0e-12)
                        dyn = juce::jlimit (0.5f, 2.0f, (float) std::sqrt (c.inPow / c.outPow));
                    target = stat * dyn;
                }
                c.autoGain += aGain * (target - c.autoGain);

                const float repG = dbToGain (c.repDb.getNextValue()) * c.autoGain;
                const float wi = c.wIn.getNextValue(), ws = c.wSync.getNextValue(), wr = c.wRepro.getNextValue();

                float out = wi * x + ws * sy * repG + wr * r * repG;
                out = x + pw * (out - x);
                data[ch][n] = out;
            }
        }
    }
}
