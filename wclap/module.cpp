/*
    CHOW Tape Model as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. CHOWTAPE_HEADLESS leaves out the editor,
    which is ui.wasm (editor.cpp). sync.h lists what the two exchange beside parameters and states.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace chowtape_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void receive (juce::AudioProcessor& processor, std::uint8_t type, const void* payload, std::size_t size) override
    {
        if (type == kFile)
            files.receive (payload, size);
        else if (Size s {}; type == kSize && read (payload, size, s) && s.width >= 10 && s.width <= 10000 && s.height >= 10 && s.height <= 10000)
            static_cast<ChowtapeModelAudioProcessor&> (processor).getMagicState().setLastEditorSize (s.width, s.height);
    }

    void opened() override
    {
        files.forget();
        justOpened = sendingFiles = true;
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        auto& p = static_cast<ChowtapeModelAudioProcessor&> (processor);

        if (sendingFiles && files.sendChanges ([&] (const auto& frame)
                                               { send (kFile, frame.data(), frame.size()); },
                                               1 << 20))
        {
            sendingFiles = false;
            send (kFiles, nullptr, 0);
        }

        if (justOpened)
            scopePosition = p.getScope().getPosition();

        // First, the rest is shown with it. The tempo is what the last block had
        const Audio audio { p.getSampleRate(), p.getPositionInfo().bpm, p.getTotalNumInputChannels(), p.getLatencySamples() };
        if (audio.sampleRate > 0.0 && (justOpened || std::memcmp (&audio, &sentAudio, sizeof (audio)) != 0))
        {
            sentAudio = audio;
            send (kAudio, &audio, sizeof (audio));
        }

        auto& timing = p.getWowFlutter();
        const Meters meters { p.getScope().getLevel (TapeScope::Input), p.getScope().getLevel (TapeScope::Output), timing.getWowMeter().getLevel(), timing.getFlutterMeter().getLevel() };
        if (justOpened || std::memcmp (&meters, &sentMeters, sizeof (meters)) != 0)
        {
            sentMeters = meters;
            send (kMeters, &meters, sizeof (meters));
        }
        justOpened = false;

        p.getScope().read (scopePosition, samples);
        if (! samples.empty())
            send (kScope, samples.data(), samples.size() * sizeof (float));
    }

    // The mix groups
    bool needsMainThread (juce::AudioProcessor& processor) const noexcept override
    {
        return static_cast<ChowtapeModelAudioProcessor&> (processor).getMixGroups().needsUpdate();
    }
    void runMainThread (juce::AudioProcessor& processor) override
    {
        static_cast<ChowtapeModelAudioProcessor&> (processor).getMixGroups().update();
    }

private:
    wclap_juce::FileSync files { getPresetFolder() };
    std::vector<float> samples;
    Meters sentMeters {};
    Audio sentAudio {};
    juce::uint32 scopePosition = 0;
    bool justOpened = false, sendingFiles = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_DISTORTION, nullptr }; // the original's

    static const PluginInfo info {
        "org.chowdsp.CHOWTapeModel",
        "CHOWTapeModel",
        "chowdsp",
        "https://github.com/jatinchowdhury18/AnalogTapeModel",
        JucePlugin_VersionString,
        "Physical modelling of a reel-to-reel tape machine",
        features,
        "/ui/index.html",
        720,
        620
    };

    return info;
}
