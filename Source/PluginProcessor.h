#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "Common/Params.h"
#include "DSP/TapeEngine.h"
#include "AI/AIAnalyzer.h"
#include "AI/TapeAI.h"
#include "Presets/PresetManager.h"

class MateoTapeProAudioProcessor : public juce::AudioProcessor
{
public:
    MateoTapeProAudioProcessor();
    ~MateoTapeProAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    mtp::PresetManager presets { apvts };
    mtp::AIAnalyzer analyzer;

    // AI w tle
    void launchAISuggestion (mtp::AnalysisResult result, int target, int character);
    bool isAIThinking() const noexcept { return aiThinking.load(); }
    bool takeAISuggestion (mtp::TapeAI::Suggestion& out);

    // mierniki i animacja (czytane przez GUI)
    std::atomic<float> vuIn[2]   { { 0.0f }, { 0.0f } };   // średni kwadrat z ostatniego bloku
    std::atomic<float> vuOut[2]  { { 0.0f }, { 0.0f } };
    std::atomic<float> peakOut[2] { { 0.0f }, { 0.0f } };  // max od ostatniego odczytu
    std::atomic<bool>  reelsRunning { false };

private:
    static void storeMax (std::atomic<float>& a, float v) noexcept;

    juce::ThreadPool aiPool { juce::ThreadPoolOptions{}.withNumberOfThreads (1).withThreadName ("Mateo Tape AI") };
    juce::CriticalSection aiLock;
    mtp::TapeAI::Suggestion aiSuggestion;
    std::atomic<bool> aiThinking { false }, aiReady { false };

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    mtp::TapeEngine engine;
    int preparedChannels = 0;
    double currentRate = 44100.0;
    int silentSamples = 1 << 30;

    struct ChannelParams { std::atomic<float>* mon; std::atomic<float>* uncal; std::atomic<float>* rec;
                           std::atomic<float>* rep; std::atomic<float>* bias; };
    ChannelParams chp[2] {};
    std::atomic<float> *pSpeed = nullptr, *pTape = nullptr, *pCal = nullptr, *pHead = nullptr, *pEmph = nullptr,
                       *pLink = nullptr, *pAuto = nullptr, *pNoise = nullptr, *pWear = nullptr, *pPower = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoTapeProAudioProcessor)
};
