#include "PresetManager.h"

namespace mtp
{
    PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state)
    {
        using S = TapeSettings;
        enum { VINT = 0, STUD, HOT, MAST, RED, NOIR };
        enum { C3 = 0, C6, C75, C9 };

        auto add = [this] (const char* cat, const char* name, TapeSettings s) { factory.add ({ PL (name), PL (cat), s }); };

        //                                               tape  speed  cal  head    emph     uncal  rec    bias  monitor   noise  wear
        add ("Clean",      "Factory Calibrated",     S::make (STUD, ips30, C6,  head12, emphNAB,  false, 6.0f,  0.0f));
        add ("Clean",      "Mastering Silk",         S::make (MAST, ips30, C3,  head1,  emphCCIR, true,  6.5f,  0.3f));
        add ("Clean",      "Golden Master 15",       S::make (MAST, ips15, C6,  head1,  emphNAB,  false, 6.0f,  0.0f));
        add ("Clean",      "Mix Bus 30 IPS Clean",   S::make (MAST, ips30, C6,  head1,  emphNAB,  false, 6.0f,  0.0f));
        add ("Clean",      "Acoustic Air",           S::make (HOT,  ips30, C3,  head1,  emphCCIR, true,  6.0f, -0.6f));

        add ("Vocals",     "Warm Lead Vocal",        S::make (STUD, ips15, C6,  head12, emphNAB,  true,  7.0f,  0.5f));
        add ("Vocals",     "Backing Vocals Velvet",  S::make (NOIR, ips15, C6,  head12, emphNAB,  true,  7.0f,  0.8f));
        add ("Vocals",     "Rap Vocal Grit",         S::make (RED,  ips15, C75, head12, emphCCIR, true,  7.5f, -0.5f));

        add ("Drums & Bass", "Drum Bus Smash",       S::make (VINT, ips15, C9,  head12, emphNAB,  true,  8.5f, -0.3f));
        add ("Drums & Bass", "Kick & Snare Punch",   S::make (STUD, ips15, C75, head1,  emphNAB,  true,  7.8f,  0.0f));
        add ("Drums & Bass", "Bass Thickener",       S::make (VINT, ips15, C75, head1,  emphNAB,  true,  7.5f,  0.5f));

        add ("Instruments", "Piano Warmth",          S::make (NOIR, ips15, C6,  head12, emphNAB,  false, 6.0f,  0.0f));
        add ("Instruments", "Synth Glue",            S::make (HOT,  ips15, C75, head12, emphNAB,  true,  7.2f,  0.0f));

        add ("Mix Bus",    "Mix Bus 15 IPS",         S::make (STUD, ips15, C6,  head12, emphNAB,  true,  6.6f,  0.0f));
        add ("Mix Bus",    "Sync Head Grit",         S::make (STUD, ips15, C75, head12, emphNAB,  true,  7.5f,  0.0f, monSync));

        {
            auto split = S::make (STUD, ips15, C6, head12, emphNAB, false, 6.0f, 0.0f);
            split.link = false;
            split.ch[0].monitor = monSync;
            split.ch[1].monitor = monRepro;
            add ("Mix Bus", "Split Texture L-Sync R-Repro", split);
        }

        add ("Character",  "Vintage Seventies",      S::make (VINT, ips15, C6,  head14, emphNAB,  true,  7.0f,  0.0f, monRepro, true, 2.0f));
        add ("Character",  "Red Tape Drive",         S::make (RED,  ips15, C9,  head12, emphCCIR, true,  8.5f,  0.0f));
        add ("Character",  "Worn Tape Vibes",        S::make (VINT, ips15, C75, head14, emphNAB,  true,  7.5f,  1.5f, monSync, true, 6.0f));
        add ("Character",  "Total Tape Meltdown",    S::make (RED,  ips15, C9,  head14, emphCCIR, true, 10.0f, -2.0f, monSync, true, 9.0f));
    }

    juce::File PresetManager::getUserFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Mateo").getChildFile ("Mateo Tape Pro").getChildFile ("Presets");
    }

    juce::Array<juce::File> PresetManager::getUserPresets() const
    {
        juce::Array<juce::File> files;
        auto folder = getUserFolder();
        if (folder.isDirectory())
            files = folder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + fileExtension);

        struct ByName { static int compareElements (const juce::File& a, const juce::File& b)
                        { return a.getFileName().compareNatural (b.getFileName()); } };
        ByName sorter;
        files.sort (sorter);
        return files;
    }

    void PresetManager::setParam (const juce::String& id, float value)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    }

    TapeSettings PresetManager::capture() const
    {
        auto v = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };
        TapeSettings s;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& c = s.ch[ch];
            c.monitor  = juce::roundToInt (v (chId (ID::monitor, ch)));
            c.uncal    = v (chId (ID::uncal, ch)) > 0.5f;
            c.record   = v (chId (ID::record, ch));
            c.repro    = v (chId (ID::repro, ch));
            c.bias     = v (chId (ID::bias, ch));
            c.meterOut = v (chId (ID::meter, ch)) > 0.5f;
        }
        s.speed     = juce::roundToInt (v (ID::speed));
        s.tape      = juce::roundToInt (v (ID::tape));
        s.cal       = juce::roundToInt (v (ID::cal));
        s.head      = juce::roundToInt (v (ID::head));
        s.emph      = juce::roundToInt (v (ID::emph));
        s.link      = v (ID::link) > 0.5f;
        s.autoLevel = v (ID::autoLevel) > 0.5f;
        s.noise     = v (ID::noise) > 0.5f;
        s.wear      = v (ID::wear);
        return s;
    }

    void PresetManager::apply (const TapeSettings& s)
    {
        // najpierw LINK, żeby edytor nie kopiował wartości między kanałami w trakcie
        setParam (ID::link, s.link ? 1.0f : 0.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto& c = s.ch[ch];
            setParam (chId (ID::monitor, ch), (float) c.monitor);
            setParam (chId (ID::uncal, ch),   c.uncal ? 1.0f : 0.0f);
            setParam (chId (ID::record, ch),  c.record);
            setParam (chId (ID::repro, ch),   c.repro);
            setParam (chId (ID::bias, ch),    c.bias);
            setParam (chId (ID::meter, ch),   c.meterOut ? 1.0f : 0.0f);
        }
        setParam (ID::speed,     (float) s.speed);
        setParam (ID::tape,      (float) s.tape);
        setParam (ID::cal,       (float) s.cal);
        setParam (ID::head,      (float) s.head);
        setParam (ID::emph,      (float) s.emph);
        setParam (ID::autoLevel, s.autoLevel ? 1.0f : 0.0f);
        setParam (ID::noise,     s.noise ? 1.0f : 0.0f);
        setParam (ID::wear,      s.wear);
    }

    void PresetManager::loadFactory (int index)
    {
        if (! juce::isPositiveAndBelow (index, factory.size()))
            return;
        apply (factory.getReference (index).settings);
        setCurrentName (factory.getReference (index).name);
    }

    std::unique_ptr<juce::XmlElement> PresetManager::toXml (const TapeSettings& s)
    {
        auto xml = std::make_unique<juce::XmlElement> ("MateoTapeProPreset");
        xml->setAttribute ("version", 1);
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto& c = s.ch[ch];
            xml->setAttribute (chId (ID::monitor, ch), c.monitor);
            xml->setAttribute (chId (ID::uncal, ch),   c.uncal);
            xml->setAttribute (chId (ID::record, ch),  (double) c.record);
            xml->setAttribute (chId (ID::repro, ch),   (double) c.repro);
            xml->setAttribute (chId (ID::bias, ch),    (double) c.bias);
            xml->setAttribute (chId (ID::meter, ch),   c.meterOut);
        }
        xml->setAttribute (ID::speed, s.speed);
        xml->setAttribute (ID::tape, s.tape);
        xml->setAttribute (ID::cal, s.cal);
        xml->setAttribute (ID::head, s.head);
        xml->setAttribute (ID::emph, s.emph);
        xml->setAttribute (ID::link, s.link);
        xml->setAttribute (ID::autoLevel, s.autoLevel);
        xml->setAttribute (ID::noise, s.noise);
        xml->setAttribute (ID::wear, (double) s.wear);
        return xml;
    }

    TapeSettings PresetManager::fromXml (const juce::XmlElement& xml, const TapeSettings& f)
    {
        TapeSettings s = f;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& c = s.ch[ch];
            c.monitor  = xml.getIntAttribute  (chId (ID::monitor, ch), c.monitor);
            c.uncal    = xml.getBoolAttribute (chId (ID::uncal, ch),   c.uncal);
            c.record   = (float) xml.getDoubleAttribute (chId (ID::record, ch), c.record);
            c.repro    = (float) xml.getDoubleAttribute (chId (ID::repro, ch),  c.repro);
            c.bias     = (float) xml.getDoubleAttribute (chId (ID::bias, ch),   c.bias);
            c.meterOut = xml.getBoolAttribute (chId (ID::meter, ch), c.meterOut);
        }
        s.speed     = xml.getIntAttribute (ID::speed, s.speed);
        s.tape      = xml.getIntAttribute (ID::tape, s.tape);
        s.cal       = xml.getIntAttribute (ID::cal, s.cal);
        s.head      = xml.getIntAttribute (ID::head, s.head);
        s.emph      = xml.getIntAttribute (ID::emph, s.emph);
        s.link      = xml.getBoolAttribute (ID::link, s.link);
        s.autoLevel = xml.getBoolAttribute (ID::autoLevel, s.autoLevel);
        s.noise     = xml.getBoolAttribute (ID::noise, s.noise);
        s.wear      = (float) xml.getDoubleAttribute (ID::wear, s.wear);
        return s;
    }

    bool PresetManager::loadUser (const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName ("MateoTapeProPreset"))
            return false;
        apply (fromXml (*xml, capture()));
        setCurrentName (file.getFileNameWithoutExtension());
        return true;
    }

    bool PresetManager::saveUser (const juce::File& file)
    {
        file.getParentDirectory().createDirectory();
        if (! toXml (capture())->writeTo (file))
            return false;
        setCurrentName (file.getFileNameWithoutExtension());
        return true;
    }

    juce::String PresetManager::getCurrentName() const
    {
        return apvts.state.getProperty ("presetName", "Factory Calibrated").toString();
    }

    void PresetManager::setCurrentName (const juce::String& name)
    {
        apvts.state.setProperty ("presetName", name, nullptr);
    }
}
