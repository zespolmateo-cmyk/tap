#include "PluginEditor.h"
#include "GUI/Layout.h"
#include "GUI/DeckArt.h"

using namespace mtp;
namespace L = mtp::layout;

namespace
{
    TapeKnob::Config levelKnob (float calPos)
    {
        TapeKnob::Config c;
        c.labels = { { 0.0f, "0" }, { 0.2f, "2" }, { 0.4f, "4" }, { 0.6f, "6" }, { 0.8f, "8" }, { 1.0f, "10" } };
        c.calPos = calPos;
        return c;
    }

    TapeKnob::Config monitorSwitch()
    {
        TapeKnob::Config c;
        c.baseSize = 100.0f; c.knobR = 21.0f; c.tickR = 27.0f; c.labelR = 40.0f; c.ticks = 0;
        c.labels = { { 0.0f, "INPUT" }, { 0.5f, "SYNC" }, { 1.0f, "REPRO" } };
        c.startAngle = juce::MathConstants<float>::twoPi - 0.873f;
        c.endAngle   = juce::MathConstants<float>::twoPi + 0.873f;
        c.chicken = true; c.lamps = true; c.labelFont = 9.0f;
        return c;
    }

    TapeKnob::Config smallKnob (std::vector<std::pair<float, juce::String>> labels, int ticks, float calPos, const juce::String& title,
                                float start = juce::MathConstants<float>::pi * 1.25f, float end = juce::MathConstants<float>::pi * 2.75f)
    {
        TapeKnob::Config c;
        c.baseSize = 56.0f; c.knobR = 13.0f; c.tickR = 16.0f; c.labelR = 23.0f; c.ticks = ticks;
        c.labels = std::move (labels); c.calPos = calPos; c.title = title; c.labelFont = 10.0f;
        c.startAngle = start; c.endAngle = end;
        return c;
    }
}

//==============================================================================
MateoTapeProAudioProcessorEditor::MateoTapeProAudioProcessorEditor (MateoTapeProAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    auto attachSlider = [this] (juce::Slider& s, const juce::String& id)
    {
        sliderAttachments.push_back (std::make_unique<SliderAttachment> (proc.apvts, id, s));
    };
    auto attachButton = [this] (juce::Button& b, const juce::String& id)
    {
        buttonAttachments.push_back (std::make_unique<ButtonAttachment> (proc.apvts, id, b));
    };

    // ---- kanały L/R ------------------------------------------------------------------------
    for (int ch = 0; ch < 2; ++ch)
    {
        recKnob[ch]  = std::make_unique<TapeKnob> (levelKnob (0.6f));
        repKnob[ch]  = std::make_unique<TapeKnob> (levelKnob (0.8f));
        monSel[ch]   = std::make_unique<TapeKnob> (monitorSwitch());
        biasKnob[ch] = std::make_unique<TapeKnob> (smallKnob ({ { 0.0f, "-" }, { 1.0f, "+" } }, 7, 0.5f, {}));
        meterToggle[ch] = std::make_unique<BatToggle> ("METER", "IN", "OUT");
        uncalToggle[ch] = std::make_unique<BatToggle> ("UNCAL", "OFF", "ON");

        for (juce::Component* c : { (juce::Component*) recKnob[ch].get(), (juce::Component*) repKnob[ch].get(),
                                    (juce::Component*) monSel[ch].get(), (juce::Component*) biasKnob[ch].get(),
                                    (juce::Component*) meterToggle[ch].get(), (juce::Component*) uncalToggle[ch].get(),
                                    (juce::Component*) &vu[ch] })
            addAndMakeVisible (c);

        attachSlider (recKnob[ch]->slider,  chId (ID::record, ch));
        attachSlider (repKnob[ch]->slider,  chId (ID::repro, ch));
        attachSlider (monSel[ch]->slider,   chId (ID::monitor, ch));
        attachSlider (biasKnob[ch]->slider, chId (ID::bias, ch));
        attachButton (*meterToggle[ch], chId (ID::meter, ch));
        attachButton (*uncalToggle[ch], chId (ID::uncal, ch));

        recKnob[ch]->slider.setTooltip (PL ("RECORD: poziom zapisu na taśmę. Więcej = mocniejsze nasycenie. Czerwony znacznik = kalibracja. Aktywne po włączeniu UNCAL."));
        repKnob[ch]->slider.setTooltip (PL ("REPRODUCE: poziom odczytu (wyjście). Czerwony znacznik = kalibracja. Aktywne po włączeniu UNCAL."));
        monSel[ch]->slider.setTooltip (PL ("MONITOR: INPUT = czysty sygnał, SYNC = głowica zapisująca (węższe, ziarniste), REPRO = pełny tor taśmy."));
        biasKnob[ch]->slider.setTooltip (PL ("BIAS: w lewo (under-bias) jaśniej i więcej zniekształceń, w prawo (over-bias) ciemniej i czyściej. Aktywne po włączeniu UNCAL."));
        meterToggle[ch]->setTooltip (PL ("METER: miernik VU pokazuje wejście (IN) albo wyjście (OUT)."));
        uncalToggle[ch]->setTooltip (PL ("UNCAL: odblokowuje RECORD, REPRODUCE i BIAS. Wyłączone = fabryczna kalibracja."));

        // LINK: zmiana w jednym kanale kopiowana do drugiego
        const int c = ch;
        recKnob[ch]->slider.onValueChange  = [this, c] { recKnob[c]->repaint();  mirrorChannel (ID::record, c); };
        repKnob[ch]->slider.onValueChange  = [this, c] { repKnob[c]->repaint();  mirrorChannel (ID::repro, c); };
        monSel[ch]->slider.onValueChange   = [this, c] { monSel[c]->repaint();   mirrorChannel (ID::monitor, c); };
        biasKnob[ch]->slider.onValueChange = [this, c] { biasKnob[c]->repaint(); mirrorChannel (ID::bias, c); };
        meterToggle[ch]->onClick = [this, c] { mirrorChannel (ID::meter, c); };
        uncalToggle[ch]->onClick = [this, c] { mirrorChannel (ID::uncal, c); syncStateFromParams (true); };
    }

    // ---- pokład ------------------------------------------------------------------------------
    addAndMakeVisible (reelL);
    addAndMakeVisible (reelR);
    addAndMakeVisible (power);
    addAndMakeVisible (display);
    addAndMakeVisible (headLamps);

    speedKnob = std::make_unique<TapeKnob> (smallKnob ({ { 0.0f, "15" }, { 1.0f, "30" } }, 2, -1.0f, {},
                                                       juce::MathConstants<float>::twoPi - 0.8f, juce::MathConstants<float>::twoPi + 0.8f));
    wearKnob  = std::make_unique<TapeKnob> (smallKnob ({}, 6, -1.0f, "WEAR"));
    addAndMakeVisible (*speedKnob);
    addAndMakeVisible (*wearKnob);
    attachSlider (speedKnob->slider, ID::speed);
    attachSlider (wearKnob->slider, ID::wear);
    attachButton (power, ID::power);

    power.setTooltip (PL ("POWER: włącza/wyłącza wtyczkę (bypass)."));
    speedKnob->slider.setTooltip (PL ("Prędkość taśmy: 15 IPS = więcej ciepła i charakteru, 30 IPS = większa precyzja i czystość."));
    wearKnob->slider.setTooltip (PL ("WEAR: zużycie taśmy - więcej wow & flutter, szumu, utrata góry i zaniki. 0 = nowa taśma."));

    for (auto* b : { &unlinkBtn, &linkBtn, &nabBtn, &ccirBtn, &autoBtn, &noiseBtn, &tapeCycle, &calCycle, &headCycle })
        addAndMakeVisible (*b);

    unlinkBtn.onClick = [this] { setParam (ID::link, 0.0f); };
    linkBtn.onClick   = [this] { setParam (ID::link, 1.0f); copyLeftToRight(); };
    nabBtn.onClick    = [this] { setParam (ID::emph, (float) emphNAB); };
    ccirBtn.onClick   = [this] { setParam (ID::emph, (float) emphCCIR); };
    autoBtn.onClick   = [this] { setParam (ID::autoLevel, param (ID::autoLevel) > 0.5f ? 0.0f : 1.0f); };
    noiseBtn.onClick  = [this] { setParam (ID::noise, param (ID::noise) > 0.5f ? 0.0f : 1.0f); };
    tapeCycle.onClick = [this] { setParam (ID::tape, (float) ((juce::roundToInt (param (ID::tape)) + 1) % kNumTapes)); };
    calCycle.onClick  = [this] { setParam (ID::cal,  (float) ((juce::roundToInt (param (ID::cal)) + 1) % 4)); };
    headCycle.onClick = [this] { setParam (ID::head, (float) ((juce::roundToInt (param (ID::head)) + 1) % 3)); };

    unlinkBtn.setTooltip (PL ("UNLINK: kanały L i R ustawiasz niezależnie (różne tekstury w lewym i prawym kanale)."));
    linkBtn.setTooltip   (PL ("LINK: lewy i prawy kanał mają identyczne ustawienia."));
    nabBtn.setTooltip    (PL ("NAB: amerykańska charakterystyka emfazy - pełniejszy dół."));
    ccirBtn.setTooltip   (PL ("CCIR: europejska charakterystyka emfazy - ciaśniejszy dół, jaśniejsza góra."));
    autoBtn.setTooltip   (PL ("AUTO-LEVEL: utrzymuje stałą głośność wyjściową nawet przy mocnym wysterowaniu taśmy."));
    noiseBtn.setTooltip  (PL ("NOISE: szum taśmy (zależy od taśmy, prędkości, szerokości głowicy i zużycia)."));
    tapeCycle.setTooltip (PL ("Następny rodzaj taśmy"));
    calCycle.setTooltip  (PL ("Poziom kalibracji: wyższy = taśma wysterowana mocniej, więcej nasycenia, mniej szumu."));
    headCycle.setTooltip (PL ("Szerokość głowicy: szersza = mniej szumu i pełniejszy dół."));

    addAndMakeVisible (grid);
    grid.onSelect = [this] (int col, int value)
    {
        setParam (col == 0 ? ID::tape : (col == 1 ? ID::cal : ID::head), (float) value);
    };
    grid.setTooltip (PL ("Kliknij pole: rodzaj taśmy (TAPE), poziom kalibracji (CAL), szerokość głowicy (HEAD)."));

    addAndMakeVisible (toast);

    // ---- presety -------------------------------------------------------------------------------
    for (auto* b : { &prevButton, &nextButton, &saveButton, &loadButton, &abButton })
        addAndMakeVisible (*b);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.onClick = [this] { loadPresetFile(); };
    abButton.onClick   = [this] { toggleAB(); };
    saveButton.setTooltip (PL ("Zapisz bieżące ustawienia jako preset użytkownika"));
    loadButton.setTooltip (PL ("Wczytaj preset z pliku"));
    abButton.setTooltip   (PL ("A/B: przełącz między dwiema wersjami ustawień"));

    addAndMakeVisible (presetBox);
    presetBox.setJustificationType (juce::Justification::centred);
    presetBox.onChange = [this] { onPresetChosen(); };
    refreshPresetList();

    // ---- AI --------------------------------------------------------------------------------------
    aiTarget.addItemList (TapeAI::targetNames(), 1);
    aiCharacter.addItemList (TapeAI::characterNames(), 1);
    aiTarget.setSelectedItemIndex ((int) proc.apvts.state.getProperty ("aiTarget", 0), juce::dontSendNotification);
    aiCharacter.setSelectedItemIndex ((int) proc.apvts.state.getProperty ("aiCharacter", 1), juce::dontSendNotification);
    aiTarget.onChange    = [this] { proc.apvts.state.setProperty ("aiTarget", aiTarget.getSelectedItemIndex(), nullptr); };
    aiCharacter.onChange = [this] { proc.apvts.state.setProperty ("aiCharacter", aiCharacter.getSelectedItemIndex(), nullptr); };
    aiTarget.setTooltip (PL ("Na czym jest wtyczka - AI porówna barwę materiału z profilem dla tego celu."));
    aiCharacter.setTooltip (PL ("Jak mocno taśma ma zabarwić dźwięk: Clean / Warm / Saturated / Lo-Fi."));

    for (juce::Component* c : { (juce::Component*) &aiTarget, (juce::Component*) &aiCharacter, (juce::Component*) &aiButton,
                                (juce::Component*) &undoButton, (juce::Component*) &initButton, (juce::Component*) &aiInfo })
        addAndMakeVisible (c);

    aiButton.setTooltip (PL ("Odtwórz utwór i kliknij: AI posłucha 6 s, dopasuje taśmę, prędkość, emfazę, bias i wysterowanie."));
    undoButton.setTooltip (PL ("Cofnij ustawienia sprzed AI"));
    initButton.setTooltip (PL ("Fabryczna kalibracja"));
    aiButton.onClick   = [this] { startOrStopAI(); };
    undoButton.onClick = [this] { undoAI(); };
    initButton.onClick = [this] { proc.presets.loadFactory (0); refreshPresetList(); };
    undoButton.setEnabled (false);

    aiInfo.setText (PL ("AI TAPE ASSIST - dopasowanie brzmienia\n"
                        "1. Wybierz cel (np. Lead Vocal, Mix Bus) i charakter (Clean / Warm / Saturated / Lo-Fi).\n"
                        "2. Odtwórz fragment utworu i kliknij AI LISTEN - AI posłucha 6 s sygnału.\n"
                        "3. AI porówna barwę z profilem, dobierze taśmę, prędkość, emfazę i bias, a wysterowanie ustawi "
                        "symulacją magnetofonu na nagranym fragmencie. Działa lokalnie. UNDO cofa zmiany."));

    // ---- rozmiar -----------------------------------------------------------------------------------
    setResizable (true, true);
    setResizeLimits (660, 572, 1440, 1248);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
    const int savedWidth = (int) proc.apvts.state.getProperty ("uiWidth", 900);
    const int w = juce::jlimit (660, 1440, savedWidth);
    setSize (w, juce::roundToInt ((float) w * (float) baseHeight / (float) baseWidth));

    syncStateFromParams (true);
    startTimerHz (30);
}

MateoTapeProAudioProcessorEditor::~MateoTapeProAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

//==============================================================================
float MateoTapeProAudioProcessorEditor::param (const juce::String& id) const
{
    return proc.apvts.getRawParameterValue (id)->load();
}

void MateoTapeProAudioProcessorEditor::setParam (const juce::String& id, float value)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void MateoTapeProAudioProcessorEditor::mirrorChannel (const char* baseId, int fromCh)
{
    if (mirroring || param (ID::link) < 0.5f)
        return;

    const juce::ScopedValueSetter<bool> guard (mirroring, true);
    const float v = param (chId (baseId, fromCh));
    if (std::abs (param (chId (baseId, 1 - fromCh)) - v) > 1.0e-6f)
        setParam (chId (baseId, 1 - fromCh), v);
}

void MateoTapeProAudioProcessorEditor::copyLeftToRight()
{
    const juce::ScopedValueSetter<bool> guard (mirroring, true);
    for (auto* id : { ID::monitor, ID::uncal, ID::record, ID::repro, ID::bias, ID::meter })
        setParam (chId (id, 1), param (chId (id, 0)));
}

void MateoTapeProAudioProcessorEditor::syncStateFromParams (bool force)
{
    // blokada pokręteł (UNCAL)
    for (int ch = 0; ch < 2; ++ch)
    {
        const bool locked = param (chId (ID::uncal, ch)) < 0.5f;
        if (force || recKnob[ch]->isLocked() != locked)
        {
            recKnob[ch]->setLocked (locked, 0.6f);
            repKnob[ch]->setLocked (locked, 0.8f);
            biasKnob[ch]->setLocked (locked, 0.5f);
        }
    }

    const bool link = param (ID::link) > 0.5f;
    linkBtn.setToggleState (link, juce::dontSendNotification);
    unlinkBtn.setToggleState (! link, juce::dontSendNotification);
    const int emph = juce::roundToInt (param (ID::emph));
    nabBtn.setToggleState (emph == emphNAB, juce::dontSendNotification);
    ccirBtn.setToggleState (emph == emphCCIR, juce::dontSendNotification);
    autoBtn.setToggleState (param (ID::autoLevel) > 0.5f, juce::dontSendNotification);
    noiseBtn.setToggleState (param (ID::noise) > 0.5f, juce::dontSendNotification);

    const int tape = juce::roundToInt (param (ID::tape));
    const int cal  = juce::roundToInt (param (ID::cal));
    const int head = juce::roundToInt (param (ID::head));
    const int speed = juce::roundToInt (param (ID::speed));
    grid.setSelection (tape, cal, head);

    const auto& tt = tapeType (tape);
    display.setText (tt.code, speedNames()[speed] + PL ("  ·  CAL ") + calNames()[cal] + PL ("  ·  ") + headNames()[head]
                                  + PL ("  ·  ") + emphNames()[emph]);

    if (tape != lastTape)
    {
        reelL.setTape (tape);
        reelR.setTape (tape);
        if (lastTape >= 0 && ! force)
            toast.show (tt.name, PL (tt.description), juce::Colour (tt.reel));
        lastTape = tape;
    }

    bool anyIn = false, anySync = false, anyRepro = false;
    for (int ch = 0; ch < 2; ++ch)
    {
        const int m = juce::roundToInt (param (chId (ID::monitor, link ? 0 : ch)));
        anyIn |= m == monInput; anySync |= m == monSync; anyRepro |= m == monRepro;
    }
    headLamps.setState (anyIn, anySync, anyRepro);

    const int pw = param (ID::power) > 0.5f ? 1 : 0;
    if (pw != lastPower)
    {
        lastPower = pw;
        const auto led = L::powerLed();
        repaint (juce::Rectangle<float> ((led.x - 12.0f) * scale, (led.y - 12.0f) * scale, 24.0f * scale, 24.0f * scale).toNearestInt());
    }
}

//==============================================================================
void MateoTapeProAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (background.isValid())
        g.drawImageAt (background, 0, 0);
    else
        g.fillAll (juce::Colours::black);
}

void MateoTapeProAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    // dioda zasilania
    const auto c = L::powerLed();
    const bool on = param (ID::power) > 0.5f;
    const float r = 4.0f * scale;
    const juce::Point<float> p (c.x * scale, c.y * scale);
    if (on)
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (Palette::ledGreen.withAlpha (0.10f * (float) (5 - i)));
            const float e = r * (1.0f + (float) i * 0.5f);
            g.fillEllipse (p.x - e, p.y - e, 2.0f * e, 2.0f * e);
        }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (p.x - r * 1.3f, p.y - r * 1.3f, r * 2.6f, r * 2.6f);
    juce::ColourGradient led (on ? juce::Colour (0xffc8ffcc) : juce::Colour (0xff10301a), p.x - r * 0.3f, p.y - r * 0.4f,
                              on ? Palette::ledGreen : juce::Colour (0xff06140a), p.x + r, p.y + r, true);
    g.setGradientFill (led);
    g.fillEllipse (p.x - r, p.y - r, 2.0f * r, 2.0f * r);
}

void MateoTapeProAudioProcessorEditor::layoutAt (juce::Component& c, juce::Rectangle<float> b)
{
    c.setBounds (juce::Rectangle<float> (b.getX() * scale, b.getY() * scale, b.getWidth() * scale, b.getHeight() * scale).toNearestInt());
}

void MateoTapeProAudioProcessorEditor::layoutCentred (juce::Component& c, juce::Point<float> centre, float w, float h)
{
    layoutAt (c, juce::Rectangle<float> (w, h).withCentre (centre));
}

void MateoTapeProAudioProcessorEditor::resized()
{
    scale = (float) getWidth() / (float) baseWidth;
    proc.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);

    // tło renderowane w rozdzielczości okna
    background = juce::Image (juce::Image::RGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), true);
    {
        juce::Graphics g (background);
        DeckArt::render (g, scale);
    }

    for (int ch = 0; ch < 2; ++ch)
    {
        layoutAt (vu[ch], L::vuBezel (ch));
        layoutCentred (*recKnob[ch], L::recCentre (ch), 110.0f, 110.0f);
        layoutCentred (*repKnob[ch], L::repCentre (ch), 110.0f, 110.0f);
        layoutCentred (*monSel[ch],  L::monCentre (ch), 100.0f, 100.0f);
        layoutCentred (*biasKnob[ch], L::biasCentre (ch), 56.0f, 56.0f);
        layoutAt (*meterToggle[ch], { L::meterCentre (ch).x - 50.0f, L::meterCentre (ch).y - 39.0f, 100.0f, 62.0f });
        layoutAt (*uncalToggle[ch], { L::uncalCentre (ch).x - 50.0f, L::uncalCentre (ch).y - 39.0f, 100.0f, 62.0f });
    }

    layoutAt (reelL, reelL.baseBounds());
    layoutAt (reelR, reelR.baseBounds());
    layoutAt (power, L::powerRocker());
    layoutAt (display, L::tapeDisplay());
    layoutCentred (*speedKnob, L::speedCentre(), 56.0f, 56.0f);
    layoutCentred (*wearKnob, L::wearCentre(), 56.0f, 56.0f);
    layoutAt (headLamps, L::headLamps());
    layoutAt (toast, L::toast());

    const auto lp = L::leftPanel();
    juce::Button* leftButtons[3][2] = { { &unlinkBtn, &linkBtn }, { &nabBtn, &ccirBtn }, { &autoBtn, &noiseBtn } };
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 2; ++col)
            layoutAt (*leftButtons[row][col], { lp.getX() + L::lpColX[col] - 40.0f, lp.getY() + L::lpRowY[row], 80.0f, L::lpRowH });

    layoutAt (grid, L::gridArea());
    const auto ga = L::gridArea();
    juce::Button* cyc[] = { &tapeCycle, &calCycle, &headCycle };
    for (int i = 0; i < 3; ++i)
        layoutAt (*cyc[i], { ga.getX() + L::gridColX[i] + L::gridColW[i] * 0.5f - 40.0f, L::rightPanel().getY() + 182.0f, 80.0f, 54.0f });

    // nagłówek
    layoutAt (prevButton, { 592.0f, 38.0f, 28.0f, 28.0f });
    layoutAt (presetBox,  { 624.0f, 38.0f, 280.0f, 28.0f });
    layoutAt (nextButton, { 908.0f, 38.0f, 28.0f, 28.0f });
    layoutAt (saveButton, { 944.0f, 38.0f, 60.0f, 28.0f });
    layoutAt (loadButton, { 1010.0f, 38.0f, 60.0f, 28.0f });
    layoutAt (abButton,   { 1076.0f, 38.0f, 48.0f, 28.0f });

    // AI
    layoutAt (aiTarget,    { 44.0f, 958.0f, 170.0f, 28.0f });
    layoutAt (aiCharacter, { 224.0f, 958.0f, 140.0f, 28.0f });
    layoutAt (aiButton,    { 378.0f, 928.0f, 176.0f, 40.0f });
    layoutAt (undoButton,  { 378.0f, 976.0f, 84.0f, 28.0f });
    layoutAt (initButton,  { 470.0f, 976.0f, 84.0f, 28.0f });
    layoutAt (aiInfo,      { 568.0f, 920.0f, 596.0f, 88.0f });
}

//==============================================================================
void MateoTapeProAudioProcessorEditor::timerCallback()
{
    // mierniki VU
    for (int ch = 0; ch < 2; ++ch)
    {
        const bool out = param (chId (ID::meter, ch)) > 0.5f;
        const float ms = out ? proc.vuOut[ch].load() : proc.vuIn[ch].load();
        vu[ch].setLevel (ms, proc.peakOut[ch].exchange (0.0f));
    }

    // szpule: prędkość kątowa = prędkość taśmy / promień nawoju
    if (proc.reelsRunning.load())
    {
        const float v = juce::roundToInt (param (ID::speed)) == ips15 ? 0.381f : 0.762f;   // m/s
        const float metersPerUnit = 0.133f / L::reelR;                                     // szpula 10.5"
        reelL.advance (-v / (L::packL * metersPerUnit) / 30.0f);
        reelR.advance (-v / (L::packR * metersPerUnit) / 30.0f);
    }

    syncStateFromParams (false);

    // AI
    const bool running = proc.analyzer.isRunning() || proc.isAIThinking();
    if (running || wasRunning)
        aiButton.setProgress (proc.analyzer.getProgress(), running, proc.isAIThinking());
    wasRunning = running;

    if (proc.analyzer.hasResult())
    {
        proc.launchAISuggestion (proc.analyzer.takeResult(), aiTarget.getSelectedItemIndex(), aiCharacter.getSelectedItemIndex());
        aiInfo.setText (PL ("AI dobiera brzmienie...\nPorównuję barwę z profilem celu i symuluję magnetofon na nagranym fragmencie, "
                            "żeby ustawić wysterowanie taśmy."));
    }

    TapeAI::Suggestion sug;
    if (proc.takeAISuggestion (sug))
        handleAIResult (sug);
}

//==============================================================================
void MateoTapeProAudioProcessorEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);

    juce::String lastCategory;
    for (int i = 0; i < proc.presets.getNumFactory(); ++i)
    {
        const auto& fp = proc.presets.getFactory (i);
        if (fp.category != lastCategory)
        {
            presetBox.addSectionHeading (fp.category);
            lastCategory = fp.category;
        }
        presetBox.addItem (fp.name, 1 + i);
    }

    const auto user = proc.presets.getUserPresets();
    if (! user.isEmpty())
    {
        presetBox.addSectionHeading ("User");
        for (int i = 0; i < user.size(); ++i)
            presetBox.addItem (user[i].getFileNameWithoutExtension(), userPresetBaseId + i);
    }

    if (hasAiPreset)
    {
        presetBox.addSectionHeading ("AI");
        presetBox.addItem (aiLastName, aiPresetId);
    }

    const auto current = proc.presets.getCurrentName();
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        if (presetBox.getItemText (i) == current)
        {
            presetBox.setSelectedItemIndex (i, juce::dontSendNotification);
            return;
        }
    presetBox.setText (current, juce::dontSendNotification);
}

void MateoTapeProAudioProcessorEditor::onPresetChosen()
{
    const int id = presetBox.getSelectedId();
    if (id <= 0)
        return;

    const juce::ScopedValueSetter<bool> guard (mirroring, true);
    if (id == aiPresetId && hasAiPreset)
    {
        proc.presets.apply (aiLastSettings);
        proc.presets.setCurrentName (aiLastName);
    }
    else if (id >= userPresetBaseId)
    {
        const auto user = proc.presets.getUserPresets();
        const int idx = id - userPresetBaseId;
        if (juce::isPositiveAndBelow (idx, user.size()))
            proc.presets.loadUser (user[idx]);
    }
    else
    {
        proc.presets.loadFactory (id - 1);
    }
    syncStateFromParams (false);
}

void MateoTapeProAudioProcessorEditor::stepPreset (int delta)
{
    const int n = presetBox.getNumItems();
    if (n == 0)
        return;
    int idx = presetBox.getSelectedItemIndex();
    if (idx < 0)
        idx = delta > 0 ? -1 : 0;
    idx = (idx + delta + n) % n;
    presetBox.setSelectedItemIndex (idx, juce::sendNotificationSync);
}

void MateoTapeProAudioProcessorEditor::savePreset()
{
    auto folder = PresetManager::getUserFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> (PL ("Zapisz preset Mateo Tape Pro"),
                                                   folder.getChildFile ("My Tape" + juce::String (PresetManager::fileExtension)),
                                                   juce::String ("*") + PresetManager::fileExtension);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f == juce::File())
                                  return;
                              proc.presets.saveUser (f.withFileExtension (PresetManager::fileExtension));
                              refreshPresetList();
                          });
}

void MateoTapeProAudioProcessorEditor::loadPresetFile()
{
    chooser = std::make_unique<juce::FileChooser> (PL ("Wczytaj preset"), PresetManager::getUserFolder(),
                                                   juce::String ("*") + PresetManager::fileExtension);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              const juce::ScopedValueSetter<bool> guard (mirroring, true);
                              if (f.existsAsFile() && proc.presets.loadUser (f))
                                  refreshPresetList();
                          });
}

void MateoTapeProAudioProcessorEditor::toggleAB()
{
    const auto current = proc.presets.capture();
    if (! abInitialised)
    {
        abSlot = current;
        abInitialised = true;
    }
    {
        const juce::ScopedValueSetter<bool> guard (mirroring, true);
        proc.presets.apply (abSlot);
    }
    abSlot = current;
    abButton.setToggleState (! abButton.getToggleState(), juce::dontSendNotification);
    abButton.setButtonText (abButton.getToggleState() ? "B" : "A/B");
}

//==============================================================================
void MateoTapeProAudioProcessorEditor::startOrStopAI()
{
    if (proc.isAIThinking())
        return;

    if (proc.analyzer.isRunning())
    {
        proc.analyzer.cancel();
        aiInfo.setText (PL ("Analiza przerwana."));
        return;
    }

    proc.analyzer.start();
    aiButton.setProgress (0.0f, true, false);
    aiInfo.setText (PL ("AI słucha...\nOdtwórz utwór - liczy się tylko fragment z sygnałem (cisza jest pomijana). Potrzeba ok. 6 s muzyki. Cel: ")
                    + aiTarget.getText() + " / " + aiCharacter.getText() + ".");
}

void MateoTapeProAudioProcessorEditor::handleAIResult (const TapeAI::Suggestion& sug)
{
    undoSettings = proc.presets.capture();
    undoName = proc.presets.getCurrentName();
    hasUndo = true;
    undoButton.setEnabled (true);

    {
        const juce::ScopedValueSetter<bool> guard (mirroring, true);
        proc.presets.apply (sug.settings);
    }
    proc.presets.setCurrentName (sug.name);

    aiLastSettings = sug.settings;
    aiLastName = sug.name;
    hasAiPreset = true;

    aiInfo.setText (sug.explanation);
    aiButton.setProgress (1.0f, false, false);
    refreshPresetList();
    syncStateFromParams (false);
}

void MateoTapeProAudioProcessorEditor::undoAI()
{
    if (! hasUndo)
        return;
    {
        const juce::ScopedValueSetter<bool> guard (mirroring, true);
        proc.presets.apply (undoSettings);
    }
    proc.presets.setCurrentName (undoName);
    hasUndo = false;
    undoButton.setEnabled (false);
    aiInfo.setText (PL ("Przywrócono ustawienia sprzed AI."));
    refreshPresetList();
}
