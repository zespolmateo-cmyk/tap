#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/TapeLookAndFeel.h"
#include "GUI/Widgets.h"
#include "GUI/ReelView.h"
#include "AI/TapeAI.h"

class MateoTapeProAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit MateoTapeProAudioProcessorEditor (MateoTapeProAudioProcessor&);
    ~MateoTapeProAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseWidth  = 1200;
    static constexpr int baseHeight = 1040;

private:
    void timerCallback() override;
    void layoutAt (juce::Component& c, juce::Rectangle<float> base);
    void layoutCentred (juce::Component& c, juce::Point<float> centre, float w, float h);

    float param (const juce::String& id) const;
    void  setParam (const juce::String& id, float value);
    void  mirrorChannel (const char* baseId, int fromCh);
    void  copyLeftToRight();
    void  syncStateFromParams (bool force);

    void refreshPresetList();
    void onPresetChosen();
    void stepPreset (int delta);
    void savePreset();
    void loadPresetFile();
    void toggleAB();

    void startOrStopAI();
    void handleAIResult (const mtp::TapeAI::Suggestion& sug);
    void undoAI();

    MateoTapeProAudioProcessor& proc;
    mtp::TapeLookAndFeel lnf;
    juce::Image background;
    float scale = 1.0f;

    // mostek mierników (L/R)
    std::unique_ptr<mtp::TapeKnob> recKnob[2], repKnob[2], monSel[2], biasKnob[2];
    std::unique_ptr<mtp::BatToggle> meterToggle[2], uncalToggle[2];
    mtp::VUMeter vu[2];

    // pokład
    mtp::ReelView reelL { 0 }, reelR { 1 };
    mtp::PowerRocker power;
    mtp::TapeDisplay display;
    std::unique_ptr<mtp::TapeKnob> speedKnob, wearKnob;
    mtp::HeadLamps headLamps;
    mtp::TapeToast toast;

    mtp::CreamButton unlinkBtn { "UNLINK" }, linkBtn { "LINK" }, nabBtn { "NAB" }, ccirBtn { "CCIR" },
                     autoBtn { "AUTO-LEVEL" }, noiseBtn { "NOISE" };
    mtp::GridDisplay grid;
    mtp::CreamButton tapeCycle { "TAPE", true }, calCycle { "CAL", true }, headCycle { "HEAD", true };

    // presety
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, loadButton { "LOAD" }, abButton { "A/B" };
    juce::ComboBox presetBox;

    // AI
    juce::ComboBox aiTarget, aiCharacter;
    mtp::AIButton aiButton;
    juce::TextButton undoButton { "UNDO" }, initButton { "INIT" };
    mtp::InfoPanel aiInfo;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;

    std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tooltipWindow { this, 700 };

    mtp::TapeSettings undoSettings, abSlot, aiLastSettings;
    juce::String undoName, aiLastName;
    bool hasUndo = false, abInitialised = false, hasAiPreset = false, wasRunning = false, mirroring = false;
    int lastTape = -1, lastPower = -1;

    static constexpr int aiPresetId = 900;
    static constexpr int userPresetBaseId = 1001;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoTapeProAudioProcessorEditor)
};
