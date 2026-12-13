#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Common/Params.h"

namespace mtp
{
    struct FactoryPreset
    {
        juce::String name;
        juce::String category;
        TapeSettings settings;
    };

    class PresetManager
    {
    public:
        explicit PresetManager (juce::AudioProcessorValueTreeState& state);

        int getNumFactory() const                      { return factory.size(); }
        const FactoryPreset& getFactory (int i) const  { return factory.getReference (i); }

        static juce::File getUserFolder();
        juce::Array<juce::File> getUserPresets() const;

        TapeSettings capture() const;
        void apply (const TapeSettings& s);

        void loadFactory (int index);
        bool loadUser (const juce::File& file);
        bool saveUser (const juce::File& file);

        juce::String getCurrentName() const;
        void setCurrentName (const juce::String& name);

        static constexpr const char* fileExtension = ".mtppreset";

        static std::unique_ptr<juce::XmlElement> toXml (const TapeSettings& s);
        static TapeSettings fromXml (const juce::XmlElement& xml, const TapeSettings& fallback);

    private:
        void setParam (const juce::String& id, float value);
        juce::AudioProcessorValueTreeState& apvts;
        juce::Array<FactoryPreset> factory;
    };
}
