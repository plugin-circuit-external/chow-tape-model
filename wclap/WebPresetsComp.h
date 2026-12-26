/*
    The preset menu in a web page. The original's asks questions with dialogs that block, which pages don't have, and lets the
    user choose a folder for the presets, which pages can't keep. Here they are in a folder of the plugin's own (PresetManager),
    a preset from a file is copied into it, and the current one can be saved to a file.
*/

#pragma once

#include "Presets/PresetManager.h"

class WebPresetsComp : public chowdsp::PresetsComp
{
public:
    explicit WebPresetsComp (chowdsp::PresetManager& presetManager)
        : PresetsComp (presetManager), presets (static_cast<::PresetManager&> (presetManager))
    {
        presetListUpdated(); // the base class has made its own menu
    }

protected:
    void saveUserPreset() override
    {
        PresetsComp::saveUserPreset(); // shows the text editor

        presetNameEditor.onReturnKey = [this]
        {
            const auto name = presetNameEditor.getText();
            presetNameEditor.setVisible (false);
            askToSave (name.trim().isEmpty() ? juce::String ("Untitled") : name.trim());
        };
    }

    int addSavePresetOptions (int optionID) override
    {
        auto* menu = presetBox.getRootMenu();
        menu->addSeparator();

        optionID = addPresetMenuItem (menu, optionID, "Reset", [this]
                                      {
                                          if (auto* current = manager.getCurrentPreset())
                                              manager.loadPreset (*current); });
        optionID = addPresetMenuItem (menu, optionID, "Save Preset As", [this]
                                      { saveUserPreset(); });

        const auto* current = manager.getCurrentPreset();
        if (current == nullptr || ! current->getPresetFile().existsAsFile())
            return optionID;

        if (current->getVendor() == manager.getUserPresetName())
            optionID = addPresetMenuItem (menu, optionID, "Resave Preset", [this]
                                          { presets.saveUserPresetAs (juce::String (manager.getCurrentPreset()->getName())); });

        return addPresetMenuItem (menu, optionID, "Delete Preset", [this]
                                  { askToDelete (manager.getCurrentPreset()->getPresetFile()); });
    }

    int addPresetFolderOptions (int optionID) override
    {
        auto* menu = presetBox.getRootMenu();
        menu->addSeparator();
        return addPresetMenuItem (menu, optionID, "Save Current Preset To File", [this]
                                  { download(); });
    }

    void loadPresetSafe (std::unique_ptr<chowdsp::Preset> preset) override
    {
        const auto file = preset != nullptr ? preset->getPresetFile() : juce::File();
        if (preset == nullptr || ! presets.canLoad (*preset) || (file.existsAsFile() && ! ::PresetManager::isForThisPlugin (file)))
            PresetsComp::loadPresetSafe (nullptr); // says so
        else if (file.existsAsFile() && ! file.isAChildOf (manager.getUserPresetPath()))
            presets.importPreset (*preset);
        else
            PresetsComp::loadPresetSafe (std::move (preset));
    }

private:
    using Safe = juce::Component::SafePointer<WebPresetsComp>;

    void askToSave (const juce::String& name)
    {
        for (const auto& [_, preset] : manager.getPresetMap())
        {
            if (preset.getPresetFile() != juce::File() && preset.getVendor() == manager.getUserPresetName() && preset.getName() == name)
            {
                const auto options = juce::MessageBoxOptions::makeOptionsOkCancel (juce::MessageBoxIconType::QuestionIcon,
                                                                                   "Save Preset",
                                                                                   "Replace the preset \"" + name + "\"?");
                juce::AlertWindow::showAsync (options, [safe = Safe (this), name] (int result)
                                              {
                                                  if (result == 1 && safe != nullptr)
                                                      safe->presets.saveUserPresetAs (name); });
                updatePresetBoxText();
                return;
            }
        }

        presets.saveUserPresetAs (name);
    }

    void askToDelete (const juce::File& file)
    {
        const auto options = juce::MessageBoxOptions::makeOptionsOkCancel (juce::MessageBoxIconType::QuestionIcon,
                                                                           "Preset Deletion",
                                                                           "Are you sure you want to delete this preset? This operation cannot be undone.");
        juce::AlertWindow::showAsync (options, [safe = Safe (this), file] (int result)
                                      {
                                          if (result != 1 || safe == nullptr)
                                              return;

                                          file.deleteFile();
                                          safe->manager.loadDefaultPreset();
                                          safe->manager.loadUserPresetsFromFolder (safe->manager.getUserPresetPath()); });
    }

    void download()
    {
        const auto* current = manager.getCurrentPreset();
        if (current == nullptr)
            return;

        // What is heard, not what the preset was before it was changed
        const auto state = presets.savePresetState();
        const auto xml = std::make_shared<std::unique_ptr<juce::XmlElement>> (chowdsp::Preset (current->getName(), current->getVendor(), *state, current->getCategory()).toXml());

        const auto name = juce::File::createLegalFileName (current->getName()).trimCharactersAtStart ("~. ");
        saver = std::make_unique<juce::FileChooser> ("Save Preset", juce::File ("/" + (name.isEmpty() ? juce::String ("Untitled") : name) + ".chowpreset"), "*.chowpreset");
        saver->launchAsync (juce::FileBrowserComponent::saveMode, [xml] (const juce::FileChooser& chooser)
                            {
                                if (*xml != nullptr && chooser.getResult() != juce::File())
                                    (*xml)->writeTo (chooser.getResult()); });
    }

    ::PresetManager& presets;
    std::unique_ptr<juce::FileChooser> saver;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WebPresetsComp)
};
