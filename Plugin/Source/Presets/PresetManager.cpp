#include "PresetManager.h"
#include "../MixGroups/MixGroupsController.h"

namespace
{
const String userPresetPath = "ChowdhuryDSP/ChowTape/UserPresets.txt";
}

PresetManager::PresetManager (AudioProcessorValueTreeState& vts) : chowdsp::PresetManager (vts)
{
    loadFactoryPresets();
    setUserPresetConfigFile (userPresetPath);

#if JUCE_IOS || (JUCE_WASM && ! CHOWTAPE_HEADLESS)
    File appDataDir = File::getSpecialLocation (File::userApplicationDataDirectory);
    auto userPresetFolder = appDataDir.getChildFile (userPresetPath).getSiblingFile ("Presets");
    if (! userPresetFolder.isDirectory())
    {
        userPresetFolder.deleteFile();
        userPresetFolder.createDirectory();
    }

    setUserPresetPath (userPresetFolder);
#endif // JUCE_IOS
}

void PresetManager::loadFactoryPresets()
{
    setDefaultPreset (chowdsp::Preset { BinaryData::Default_chowpreset, BinaryData::Default_chowpresetSize });

    std::vector<chowdsp::Preset> factoryPresets;

    // CHOW
    factoryPresets.emplace_back (BinaryData::TC260_chowpreset, BinaryData::TC260_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::LoFi_chowpreset, BinaryData::LoFi_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::WoozyChorus_chowpreset, BinaryData::WoozyChorus_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::OldTape_chowpreset, BinaryData::OldTape_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Underbiased_chowpreset, BinaryData::Underbiased_chowpresetSize);

    // SINK
    factoryPresets.emplace_back (BinaryData::SNK_BassPusher_chowpreset, BinaryData::SNK_BassPusher_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_Chorus2_chowpreset, BinaryData::SNK_Chorus2_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_Chorus3_chowpreset, BinaryData::SNK_Chorus3_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_Chorus4_chowpreset, BinaryData::SNK_Chorus4_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_CleanFat_chowpreset, BinaryData::SNK_CleanFat_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_Fat2_chowpreset, BinaryData::SNK_Fat2_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_Gritty_chowpreset, BinaryData::SNK_Gritty_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_Gritty2_chowpreset, BinaryData::SNK_Gritty2_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_lofi_chowpreset, BinaryData::SNK_lofi_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::SNK_SlightlyWobbly_chowpreset, BinaryData::SNK_SlightlyWobbly_chowpresetSize);

    // AEIOU
    factoryPresets.emplace_back (BinaryData::AEIOU_DisintegratedMemories_chowpreset, BinaryData::AEIOU_DisintegratedMemories_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::AEIOU_FunkThat1987_chowpreset, BinaryData::AEIOU_FunkThat1987_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::AEIOU_HelloHangover_chowpreset, BinaryData::AEIOU_HelloHangover_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::AEIOU_IHaveARadio_chowpreset, BinaryData::AEIOU_IHaveARadio_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::AEIOU_Warehouse1997_chowpreset, BinaryData::AEIOU_Warehouse1997_chowpresetSize);

    // Carter
    factoryPresets.emplace_back (BinaryData::Bad_Tape_Good_Player_chowpreset, BinaryData::Bad_Tape_Good_Player_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Cozy_Unstable_chowpreset, BinaryData::Cozy_Unstable_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Fast_Wobble_chowpreset, BinaryData::Fast_Wobble_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Found_Tape_Player_chowpreset, BinaryData::Found_Tape_Player_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Good_Tape_Bad_Player_chowpreset, BinaryData::Good_Tape_Bad_Player_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::INIT_chowpreset, BinaryData::INIT_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Just_Warmth_chowpreset, BinaryData::Just_Warmth_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Low_Cut_High_Cut_chowpreset, BinaryData::Low_Cut_High_Cut_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Old_Telephone_chowpreset, BinaryData::Old_Telephone_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Punchy_Lofi_Drums_chowpreset, BinaryData::Punchy_Lofi_Drums_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::That_Dirty_LoFi_chowpreset, BinaryData::That_Dirty_LoFi_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::ThatDirtyLofi_Less_Noise_chowpreset, BinaryData::ThatDirtyLofi_Less_Noise_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Underwater_chowpreset, BinaryData::Underwater_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Perc__Noise_After_Hit_chowpreset, BinaryData::Perc__Noise_After_Hit_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::Bass__Sub_Beef_chowpreset, BinaryData::Bass__Sub_Beef_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Bass__Warm_Tape_chowpreset, BinaryData::Bass__Warm_Tape_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Bass__808_Comp_and_Tone_chowpreset, BinaryData::Bass__808_Comp_and_Tone_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Bass__808_Maker_chowpreset, BinaryData::Bass__808_Maker_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::Guitar__Phaser_Like_chowpreset, BinaryData::Guitar__Phaser_Like_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Guitar__Short_Plucked_chowpreset, BinaryData::Guitar__Short_Plucked_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Guitar__Slower_Chorus_chowpreset, BinaryData::Guitar__Slower_Chorus_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Guitar__Vintage_Chorus_chowpreset, BinaryData::Guitar__Vintage_Chorus_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Guitar__Breaking_Up_chowpreset, BinaryData::Guitar__Breaking_Up_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::High_Hats__Hats_Shorter_chowpreset, BinaryData::High_Hats__Hats_Shorter_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::High_Hats__Lofi_Vibe_chowpreset, BinaryData::High_Hats__Lofi_Vibe_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::High_Hats__Old_MPC_chowpreset, BinaryData::High_Hats__Old_MPC_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::Kick__A_Little_Punch_chowpreset, BinaryData::Kick__A_Little_Punch_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Kick__Broken_Kick_chowpreset, BinaryData::Kick__Broken_Kick_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Kick__In_the_Cut_chowpreset, BinaryData::Kick__In_the_Cut_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Kick__LoFi_Kick_chowpreset, BinaryData::Kick__LoFi_Kick_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Kick__LoFi_Kick_Short_chowpreset, BinaryData::Kick__LoFi_Kick_Short_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Kick__Punch_Hi_Cut_chowpreset, BinaryData::Kick__Punch_Hi_Cut_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::Mix__Cassette_Like_chowpreset, BinaryData::Mix__Cassette_Like_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Mix__Super_LoFi_chowpreset, BinaryData::Mix__Super_LoFi_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Mix__30ips_Glue_chowpreset, BinaryData::Mix__30ips_Glue_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::Just_Tape_Noise_chowpreset, BinaryData::Just_Tape_Noise_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Subtle_Tape_Noise_chowpreset, BinaryData::Subtle_Tape_Noise_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Tape_Noise_Hard_Rain_chowpreset, BinaryData::Tape_Noise_Hard_Rain_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Tape_Noise_Rain_chowpreset, BinaryData::Tape_Noise_Rain_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::Almost_LoFi_Piano_chowpreset, BinaryData::Almost_LoFi_Piano_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Piano__Clean_Cassette_chowpreset, BinaryData::Piano__Clean_Cassette_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Piano__Dirtier_Cassette_chowpreset, BinaryData::Piano__Dirtier_Cassette_chowpresetSize);

    factoryPresets.emplace_back (BinaryData::Snare__Almost_Bitcrushed_chowpreset, BinaryData::Snare__Almost_Bitcrushed_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Snare__Cut_the_Lows_chowpreset, BinaryData::Snare__Cut_the_Lows_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Snare__LoFi_Vibe_chowpreset, BinaryData::Snare__LoFi_Vibe_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Snare__Shorter_LoFi_chowpreset, BinaryData::Snare__Shorter_LoFi_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Snare__Shorter_Snare_chowpreset, BinaryData::Snare__Shorter_Snare_chowpresetSize);

    // Cool WAV
    factoryPresets.emplace_back (BinaryData::CoolWAV_ChewLoss_chowpreset, BinaryData::CoolWAV_ChewLoss_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_DriftwithMe_chowpreset, BinaryData::CoolWAV_DriftwithMe_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_GoodbyeHighs_chowpreset, BinaryData::CoolWAV_GoodbyeHighs_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_HeavyDrumloop_chowpreset, BinaryData::CoolWAV_HeavyDrumloop_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_StudioTime_chowpreset, BinaryData::CoolWAV_StudioTime_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_TapeWide_chowpreset, BinaryData::CoolWAV_TapeWide_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_ThatsCool_chowpreset, BinaryData::CoolWAV_ThatsCool_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_VibeDrive_chowpreset, BinaryData::CoolWAV_VibeDrive_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_Wack_chowpreset, BinaryData::CoolWAV_Wack_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::CoolWAV_WowDude_chowpreset, BinaryData::CoolWAV_WowDude_chowpresetSize);

    // RK
    factoryPresets.emplace_back (BinaryData::Bleak_chowpreset, BinaryData::Bleak_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Crane_I_chowpreset, BinaryData::Crane_I_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Crane_II_chowpreset, BinaryData::Crane_II_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Flavor_I_chowpreset, BinaryData::Flavor_I_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Flavor_II_chowpreset, BinaryData::Flavor_II_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Flow_I_chowpreset, BinaryData::Flow_I_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Flow_II_chowpreset, BinaryData::Flow_II_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::High_Sauce_I_chowpreset, BinaryData::High_Sauce_I_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::High_Sauce_II_chowpreset, BinaryData::High_Sauce_II_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Low_Grinder_chowpreset, BinaryData::Low_Grinder_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Low_Rider_chowpreset, BinaryData::Low_Rider_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Low_Smasher_chowpreset, BinaryData::Low_Smasher_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Solid_Tape_I_chowpreset, BinaryData::Solid_Tape_I_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Solid_Tape_II_chowpreset, BinaryData::Solid_Tape_II_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Spice_I_chowpreset, BinaryData::Spice_I_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::Spice_II_chowpreset, BinaryData::Spice_II_chowpresetSize);
    factoryPresets.emplace_back (BinaryData::String_Mojo_chowpreset, BinaryData::String_Mojo_chowpresetSize);

    addPresets (factoryPresets);
    loadDefaultPreset();
}

chowdsp::Preset PresetManager::loadUserPresetFromFile (const File& file)
{
    chowdsp::Preset compatiblePreset { file };
    if (compatiblePreset.isValid())
        return std::move (compatiblePreset);

    auto xml = XmlDocument::parse (file);
    if (xml == nullptr)
        return compatiblePreset;

    if (xml->getTagName() != chowdsp::Preset::presetTag.toString())
        return compatiblePreset;

    auto name = xml->getStringAttribute (chowdsp::Preset::nameTag);
    if (name.isEmpty())
        return compatiblePreset;

    auto vendor = xml->getStringAttribute (chowdsp::Preset::vendorTag);
    if (vendor.isEmpty())
    {
        vendor = name.upToFirstOccurrenceOf ("_", false, false);
        name = name.fromLastOccurrenceOf ("_", false, false);
    }

    auto category = xml->getStringAttribute (chowdsp::Preset::categoryTag);

    auto* xmlState = xml->getChildElement (0);
    if (xmlState == nullptr)
        return compatiblePreset;

    return { name, vendor, *xmlState, category, file };
}

void PresetManager::loadPresetState (const XmlElement* xml)
{
    StringArray presetAgnosticParams { "os_factor",
                                       "os_mode",
                                       "os_render_factor",
                                       "os_render_mode",
                                       "os_render_like_realtime",
                                       MixGroupsConstants::mixGroupParamID };

    auto newState = juce::ValueTree::fromXml (*xml);
    for (auto& param : presetAgnosticParams)
    {
        auto curParamTree = vts.state.getChildWithProperty ("id", param);
        jassert (curParamTree.isValid());

        auto presetParamTree = newState.getChildWithProperty ("id", param);
        if (presetParamTree.isValid())
            presetParamTree.copyPropertiesFrom (curParamTree, nullptr);
        else
            newState.appendChild (curParamTree.createCopy(), nullptr);
    }

    // A damaged file can have "nan", which the filters would never get rid of
    for (auto param : newState)
        if (const auto* parameter = vts.getParameter (param["id"].toString()); parameter != nullptr && ! std::isfinite ((float) param["value"]))
            param.setProperty ("value", parameter->convertFrom0to1 (parameter->getDefaultValue()), nullptr);

    vts.replaceState (newState);
}

#if JUCE_WASM
void PresetManager::loadUserPresetsFromFolder (const File& folder)
{
    const auto isUserPreset = [] (const chowdsp::Preset& preset)
    { return preset.getPresetFile() != File(); };

    // The current preset may be one of those that are replaced
    if (currentPreset != nullptr && currentPreset != keepAlivePreset.get() && isUserPreset (*currentPreset))
    {
        keepAlivePreset = std::make_unique<chowdsp::Preset> (currentPreset->toXml().get());
        currentPreset = keepAlivePreset.get();
    }

    // Also those of other vendors, or they would be there twice
    for (auto it = presetMap.begin(); it != presetMap.end();)
        it = isUserPreset (it->second) ? presetMap.erase (it) : std::next (it);

    auto files = folder.findChildFiles (File::findFiles, true, "*.chowpreset");
    files.sort();

    std::vector<chowdsp::Preset> presets;
    for (const auto& file : files)
    {
        auto preset = loadUserPresetFromFile (file);
        if (canLoad (preset) && isForThisPlugin (file))
            presets.push_back (std::move (preset));
    }
    addPresets (presets);

    // A state may name its preset before the preset's file is here
    if (currentPreset != nullptr)
    {
        for (const auto& [_, preset] : presetMap)
        {
            if (isUserPreset (preset) && preset == *currentPreset)
            {
                currentPreset = &preset;
                triggerPresetListUpdate();
                break;
            }
        }
    }
}

bool PresetManager::canLoad (const chowdsp::Preset& preset) const
{
    if (! preset.isValid() || ! preset.getState()->hasTagName (vts.state.getType().toString()))
        return false;

    // The author's other plugins have presets of the same kind
    for (const auto* param : preset.getState()->getChildIterator())
        if (vts.getParameter (param->getStringAttribute ("id")) != nullptr)
            return true;
    return false;
}

bool PresetManager::isForThisPlugin (const File& file)
{
    const auto xml = XmlDocument::parse (file);
    return xml != nullptr && xml->getStringAttribute (chowdsp::Preset::pluginTag, JucePlugin_Name) == JucePlugin_Name;
}

File PresetManager::getFileFor (const String& name, const String& vendor, bool mayReplace) const
{
    // The menu shows the name in the file, the file's own only has to be legal
    auto fileName = File::createLegalFileName (name).trimCharactersAtStart ("~. ").trimEnd();
    while (fileName.getNumBytesAsUTF8() > 200)
        fileName = fileName.dropLastCharacters (1);
    if (fileName.isEmpty())
        fileName = "Untitled";

    const auto folder = getUserPresetPath();
    for (int i = 1;; ++i)
    {
        const auto file = folder.getChildFile (fileName + (i > 1 ? " (" + String (i) + ")" : String()) + ".chowpreset");
        if (! file.exists())
            return file;

        if (! mayReplace)
            continue;

        const chowdsp::Preset other { file };
        if (other.getName() == name && other.getVendor() == vendor)
            return file;
    }
}

void PresetManager::storeAndLoad (std::unique_ptr<chowdsp::Preset> preset, bool mayReplace)
{
    preset->toFile (getFileFor (preset->getName(), preset->getVendor(), mayReplace));

    const auto previous = std::exchange (keepAlivePreset, std::move (preset)); // may be the current one until the next line
    loadPreset (*keepAlivePreset);
    loadUserPresetsFromFolder (getUserPresetPath());
}

void PresetManager::saveUserPresetAs (const String& name)
{
    const auto state = savePresetState();
    storeAndLoad (std::make_unique<chowdsp::Preset> (name.trim().isEmpty() ? String ("Untitled") : name.trim(), getUserPresetName(), *state), true);
}

void PresetManager::importPreset (const chowdsp::Preset& presetFromFile)
{
    // Without the values that loadPresetState() would not take, or the stored preset would never equal the one in a state
    const auto cleanXml = presetFromFile.toXml();
    if (auto* parameters = cleanXml->getChildByName (vts.state.getType().toString()))
        for (auto* param : parameters->getChildIterator())
            if (const auto* parameter = vts.getParameter (param->getStringAttribute ("id")); parameter != nullptr && ! std::isfinite ((float) var (param->getStringAttribute ("value"))))
                param->setAttribute ("value", parameter->convertFrom0to1 (parameter->getDefaultValue()));
    const chowdsp::Preset preset { cleanXml.get() };

    loadUserPresetsFromFolder (getUserPresetPath());

    // "Echo", "Echo 2", "Echo 3", but "Tape 201", "Tape 201 2"
    auto baseName = preset.getName();
    int number = 1;
    if (const auto ending = baseName.fromLastOccurrenceOf (" ", false, false); ending.length() < 3 && ending == String (ending.getIntValue()) && ending.getIntValue() > 1)
    {
        number = ending.getIntValue();
        baseName = baseName.upToLastOccurrenceOf (" ", false, false);
    }

    auto name = preset.getName();
    for (;; name = baseName + " " + String (++number))
    {
        const auto existing = std::find_if (presetMap.begin(), presetMap.end(), [&] (const auto& entry)
                                            { return entry.second.getName() == name && entry.second.getVendor() == preset.getVendor(); });
        if (existing == presetMap.end())
            break;

        const auto& other = existing->second;
        if (other.getCategory() == preset.getCategory() && other.getState()->isEquivalentTo (preset.getState(), true) && other.extraInfo.isEquivalentTo (&preset.extraInfo, true))
        {
            loadPreset (other);
            return;
        }
    }

    const auto xml = preset.toXml();
    xml->setAttribute (chowdsp::Preset::nameTag, name);
    storeAndLoad (std::make_unique<chowdsp::Preset> (xml.get()), false);
}
#endif // JUCE_WASM
