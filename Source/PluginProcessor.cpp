#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mtp;

MateoTapeProAudioProcessor::MateoTapeProAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MateoTapePro", createParameterLayout())
{
    for (int ch = 0; ch < 2; ++ch)
    {
        chp[ch].mon   = apvts.getRawParameterValue (chId (ID::monitor, ch));
        chp[ch].uncal = apvts.getRawParameterValue (chId (ID::uncal, ch));
        chp[ch].rec   = apvts.getRawParameterValue (chId (ID::record, ch));
        chp[ch].rep   = apvts.getRawParameterValue (chId (ID::repro, ch));
        chp[ch].bias  = apvts.getRawParameterValue (chId (ID::bias, ch));
    }
    pSpeed = apvts.getRawParameterValue (ID::speed);
    pTape  = apvts.getRawParameterValue (ID::tape);
    pCal   = apvts.getRawParameterValue (ID::cal);
    pHead  = apvts.getRawParameterValue (ID::head);
    pEmph  = apvts.getRawParameterValue (ID::emph);
    pLink  = apvts.getRawParameterValue (ID::link);
    pAuto  = apvts.getRawParameterValue (ID::autoLevel);
    pNoise = apvts.getRawParameterValue (ID::noise);
    pWear  = apvts.getRawParameterValue (ID::wear);
    pPower = apvts.getRawParameterValue (ID::power);

    apvts.state.setProperty ("presetName", "Factory Calibrated", nullptr);
    apvts.state.setProperty ("aiTarget", 0, nullptr);
    apvts.state.setProperty ("aiCharacter", 1, nullptr);
}

MateoTapeProAudioProcessor::~MateoTapeProAudioProcessor()
{
    aiPool.removeAllJobs (true, 10000);
}

juce::AudioProcessorValueTreeState::ParameterLayout MateoTapeProAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto knobText = [] (float v, int) { return String (v, 1); };
    auto biasText = [] (float v, int) { return (v > 0.0f ? "+" : "") + String (v, 1); };

    for (int ch = 0; ch < 2; ++ch)
    {
        const String side = ch == 0 ? "L " : "R ";
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { chId (ID::monitor, ch), 1 }, side + "Monitor", monitorNames(), monRepro));
        layout.add (std::make_unique<AudioParameterBool>   (ParameterID { chId (ID::uncal, ch), 1 },   side + "Uncalibrate", false));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { chId (ID::record, ch), 1 },  side + "Record",
                        NormalisableRange<float> (0.0f, 10.0f, 0.01f), kRecCal, AudioParameterFloatAttributes().withStringFromValueFunction (knobText)));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { chId (ID::repro, ch), 1 },   side + "Reproduce",
                        NormalisableRange<float> (0.0f, 10.0f, 0.01f), kRepCal, AudioParameterFloatAttributes().withStringFromValueFunction (knobText)));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { chId (ID::bias, ch), 1 },    side + "Bias",
                        NormalisableRange<float> (-3.0f, 3.0f, 0.01f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (biasText)));
        layout.add (std::make_unique<AudioParameterBool>   (ParameterID { chId (ID::meter, ch), 1 },   side + "Meter Out", true));
    }

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::speed, 1 }, "Tape Speed", speedNames(), ips30));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::tape, 1 },  "Tape Type", tapeCodes(), 1));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::cal, 1 },   "Calibration", calNames(), 1));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::head, 1 },  "Head Width", headNames(), head12));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::emph, 1 },  "Emphasis EQ", emphNames(), emphNAB));
    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { ID::link, 1 },  "Link", true));
    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { ID::autoLevel, 1 }, "Auto-Level", true));
    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { ID::noise, 1 }, "Tape Noise", false));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::wear, 1 },  "Tape Wear",
                    NormalisableRange<float> (0.0f, 10.0f, 0.01f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (knobText)));
    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { ID::power, 1 }, "Power", true));

    return layout;
}

bool MateoTapeProAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void MateoTapeProAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate;
    preparedChannels = juce::jmax (1, juce::jmin (2, getTotalNumOutputChannels()));

    // 4x oversampling (2 stopnie IIR) - czyste nasycenie bez aliasingu
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) preparedChannels, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampling->initProcessing ((size_t) juce::jmax (1, samplesPerBlock));

    engine.prepare (sampleRate * 4.0, preparedChannels);
    analyzer.prepare (sampleRate);

    setLatencySamples (juce::roundToInt (oversampling->getLatencyInSamples() + TapeEngine::kBaseDelay * sampleRate));
}

void MateoTapeProAudioProcessor::storeMax (std::atomic<float>& a, float v) noexcept
{
    float prev = a.load();
    while (v > prev && ! a.compare_exchange_weak (prev, v)) {}
}

void MateoTapeProAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, numSamples);

    const int nCh = juce::jmin (preparedChannels, buffer.getNumChannels());
    if (nCh <= 0 || numSamples == 0 || oversampling == nullptr)
        return;

    // ---- mierniki wejścia, AI, ruch szpul -------------------------------------------
    float inMag = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        const int src = juce::jmin (ch, nCh - 1);
        const float rms = buffer.getRMSLevel (src, 0, numSamples);
        vuIn[ch].store (rms * rms);
        inMag = juce::jmax (inMag, buffer.getMagnitude (src, 0, numSamples));
    }
    analyzer.process (buffer.getReadPointer (0), buffer.getReadPointer (nCh > 1 ? 1 : 0), numSamples);

    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            playing = pos->getIsPlaying();

    silentSamples = inMag > 1.0e-4f ? 0 : juce::jmin (silentSamples + numSamples, 1 << 30);
    const bool power = pPower->load() > 0.5f;
    reelsRunning.store (power && (playing || silentSamples < (int) (0.5 * currentRate)));

    // ---- parametry -----------------------------------------------------------------------
    EngineParams p;
    const bool link = pLink->load() > 0.5f;
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto& c = chp[link ? 0 : ch];
        const bool uncal = c.uncal->load() > 0.5f;
        p.ch[ch].monitor = juce::roundToInt (c.mon->load());
        p.ch[ch].recDb   = uncal ? recKnobToDb (c.rec->load()) : 0.0f;
        p.ch[ch].repDb   = uncal ? repKnobToDb (c.rep->load()) : 0.0f;
        p.ch[ch].bias    = uncal ? c.bias->load() : 0.0f;
    }
    p.speed     = juce::roundToInt (pSpeed->load());
    p.tape      = juce::roundToInt (pTape->load());
    p.cal       = juce::roundToInt (pCal->load());
    p.head      = juce::roundToInt (pHead->load());
    p.emph      = juce::roundToInt (pEmph->load());
    p.autoLevel = pAuto->load() > 0.5f;
    p.noise     = pNoise->load() > 0.5f;
    p.wear      = pWear->load();
    p.power     = power;

    // ---- 4x oversampling + silnik taśmy ----------------------------------------------------
    juce::dsp::AudioBlock<float> block (buffer);
    auto io = block.getSubsetChannelBlock (0, (size_t) nCh);
    auto up = oversampling->processSamplesUp (io);

    float* ptrs[2] = { up.getChannelPointer (0), up.getChannelPointer (nCh > 1 ? 1 : 0) };
    engine.process (ptrs, nCh, (int) up.getNumSamples(), p);

    oversampling->processSamplesDown (io);

    // ---- mierniki wyjścia -------------------------------------------------------------------
    for (int ch = 0; ch < 2; ++ch)
    {
        const int src = juce::jmin (ch, nCh - 1);
        const float rms = buffer.getRMSLevel (src, 0, numSamples);
        vuOut[ch].store (rms * rms);
        storeMax (peakOut[ch], buffer.getMagnitude (src, 0, numSamples));
    }
}

void MateoTapeProAudioProcessor::launchAISuggestion (AnalysisResult result, int target, int character)
{
    aiReady.store (false);
    aiThinking.store (true);
    aiPool.addJob ([this, r = std::move (result), target, character]
    {
        auto sug = TapeAI::suggest (r, target, character);
        {
            const juce::ScopedLock sl (aiLock);
            aiSuggestion = std::move (sug);
        }
        aiThinking.store (false);
        aiReady.store (true);
    });
}

bool MateoTapeProAudioProcessor::takeAISuggestion (TapeAI::Suggestion& out)
{
    if (! aiReady.exchange (false))
        return false;
    const juce::ScopedLock sl (aiLock);
    out = aiSuggestion;
    return true;
}

juce::AudioProcessorEditor* MateoTapeProAudioProcessor::createEditor()
{
    return new MateoTapeProAudioProcessorEditor (*this);
}

void MateoTapeProAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MateoTapeProAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MateoTapeProAudioProcessor();
}
