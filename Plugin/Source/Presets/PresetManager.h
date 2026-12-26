#ifndef PRESETMANAGER_H_INCLUDED
#define PRESETMANAGER_H_INCLUDED

#include "JuceHeader.h"

class PresetManager : public chowdsp::PresetManager
{
public:
    PresetManager (AudioProcessorValueTreeState& vts);

    chowdsp::Preset loadUserPresetFromFile (const File& file) override;
    void loadPresetState (const XmlElement* xml) override;

#if JUCE_WASM
    // The user's presets are in a folder of the plugin's own that nobody else can reach, and arrive there while it runs.

    void loadUserPresetsFromFolder (const File& folder) override;

    /** Saves the current state under any name and loads it. Replaces the user's preset of that name. */
    void saveUserPresetAs (const String& name);

    /** Copies a preset into the user's folder and loads it. It never replaces another one: it gets a free name, or if the same
        preset is already there, that one is loaded. */
    void importPreset (const chowdsp::Preset& preset);

    /** False for what would replace the plugin's state with something else. */
    bool canLoad (const chowdsp::Preset& preset) const;
    static bool isForThisPlugin (const File& file);
    using chowdsp::PresetManager::savePresetState;
#endif

private:
#if JUCE_WASM
    File getFileFor (const String& name, const String& vendor, bool mayReplace) const;
    void storeAndLoad (std::unique_ptr<chowdsp::Preset> preset, bool mayReplace);
#endif

    void loadFactoryPresets();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};

#endif // PRESETMANAGER_H_INCLUDED
