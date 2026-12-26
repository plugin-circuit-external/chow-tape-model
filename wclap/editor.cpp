/*
    CHOW Tape Model's editor as ui.wasm.

    The original editor runs on the original's processor, which never processes audio here. The kit's bridge carries the
    parameters and states. The rest is the glue in this file, see sync.h: the user's presets, the editor's size, the scope
    and the meters.

    The exports at the end are called from webclap-ui.js.
*/

#include <emscripten.h>

#include <wclap_juce/editor.h>
#include <wclap_juce/editor_bridge.h>

#include "WebFonts.h"
#include "Presets/PresetManager.h"
#include "sync.h"

EM_JS (void, wclap_js_send, (const void* data, int size), {
    const host = Module["webclapHost"];
    if (host && host.send)
        host.send (HEAPU8.slice (data, data + size));
});

// The log asks for it. JUCE has none for WebAssembly
void juce::SystemStats::setApplicationCrashHandler (CrashHandlerFunction) {}

namespace
{
using namespace chowtape_sync;

void sendToHost (const void* data, size_t size) { wclap_js_send (data, (int) size); }

struct App final : private chowdsp::PresetManager::Listener
{
    explicit App (double ratio) : pixelRatio (ratio) {}

    void start()
    {
        processor = std::make_unique<ChowtapeModelAudioProcessor>();
        // While the editor is made, chowdsp's LNFAllocator takes away the processor's look and feel, which has the font. JUCE keeps the typefaces it knows
        for (auto style : { juce::Font::plain, juce::Font::bold })
            juce::Font (juce::FontOptions (12.0f, style)).getTypefacePtr();
        show (Audio { 48000.0, 120.0, 2, 0 }); // until the module's comes

        bridge = std::make_unique<juce::webclap::ProcessorBridge> (*processor, sendToHost);
        bridge->onPluginFrame = [this] (auto type, const auto* payload, auto size)
        { receive (type, payload, size); };

        processor->getPresetManager().addListener (this);
        bridge->sendHello();
    }

    int frame (double timeMs)
    {
        if (startTime < 0)
            startTime = timeMs;

        // It reads its size when it is made. Without an answer from the module after a second, it shows the defaults
        if (editor == nullptr && ((bridge->getSnapshotsReceived() > 0 && filesReceived) || timeMs - startTime > 1000.0))
            createEditor();

        const auto changed = juce::webclap::tick (timeMs);

        if (editor != nullptr)
            followSize();
        files.sendChanges ([this] (const auto& f)
                           { bridge->sendPluginFrame (kFile, f.data(), f.size()); },
                           4 << 20);
        bridge->flush();
        return changed ? (int) juce::webclap::getDirtyRects().size() : 0;
    }

    std::unique_ptr<ChowtapeModelAudioProcessor> processor;
    std::unique_ptr<juce::webclap::ProcessorBridge> bridge;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    double pixelRatio;

private:
    void createEditor()
    {
        editor.reset (processor->createEditorIfNeeded());
        editor->setTopLeftPosition (0, 0);
        lastWidth = editor->getWidth();
        lastHeight = editor->getHeight();
        isLate = bridge->getSnapshotsReceived() == 0;
        juce::webclap::setDesktop (lastWidth, lastHeight, pixelRatio);

        editor->addToDesktop (0);
        editor->setVisible (true);
        bridge->sendResize (lastWidth, lastHeight);
    }

    void followSize()
    {
        // The module's size comes after the editor was made if the host starts it late
        if (isLate && bridge->getSnapshotsReceived() > 0)
        {
            isLate = false;
            if (int width = 0, height = 0; ! userResized && processor->getMagicState().getLastEditorSize (width, height))
                editor->setSize (width, height);
        }

        const auto width = editor->getWidth(), height = editor->getHeight();
        if (width == lastWidth && height == lastHeight)
            return;

        lastWidth = width;
        lastHeight = height;
        userResized = true;
        bridge->sendResize (width, height);
        const Size size { width, height };
        bridge->sendPluginFrame (kSize, &size, sizeof (size));
    }

    void receive (juce::uint8 type, const juce::uint8* payload, size_t size)
    {
        if (type == kFile)
        {
            files.receive (payload, size);
        }
        else if (type == kFiles)
        {
            filesReceived = true;
            processor->getPresetManager().loadUserPresetsFromFolder (getPresetFolder());
        }
        else if (type == kAudio)
        {
            Audio audio {};
            if (read (payload, size, audio) && audio.sampleRate >= 1000.0 && audio.sampleRate <= 1.0e6 && audio.numChannels > 0 && audio.numChannels <= 64)
                show (audio);
        }
        else if (type == kMeters)
        {
            Meters meters {};
            if (read (payload, size, meters))
            {
                processor->getScope().setLevels (meters.input, meters.output);
                processor->getWowFlutter().getWowMeter().setLevel (meters.wow);
                processor->getWowFlutter().getFlutterMeter().setLevel (meters.flutter);
            }
        }
        else if (type == kScope && size > 0 && size % sizeof (float) == 0)
        {
            const auto maximum = (int) (processor->getSampleRate() / 2); // the scope holds a second
            const auto numSamples = juce::jmin ((int) (size / sizeof (float)), maximum);
            samples.setSize (1, numSamples, false, false, true);
            std::memcpy (samples.getWritePointer (0), payload + size - (size_t) numSamples * sizeof (float), (size_t) numSamples * sizeof (float));
            processor->getScope().MagicOscilloscope::pushSamples (samples);
        }
    }

    /** What prepareToPlay does for the editor. All of it would take the memory for the delay lines and load the neural networks. */
    void show (const Audio& audio)
    {
        constexpr auto blockSize = 32; // the oversampling's menu asks only for its latency
        processor->setTempo (audio.bpm);
        processor->setIsStereo (audio.numChannels == 2);

        const auto rateChanged = ! juce::exactlyEqual (audio.sampleRate, processor->getSampleRate());
        if (rateChanged)
        {
            processor->setRateAndBufferSizeDetails (audio.sampleRate, blockSize);
            processor->getScope().prepareToPlay (audio.sampleRate, blockSize);
        }

        if (rateChanged || audio.latency != processor->getLatencySamples())
        {
            processor->setLatencySamples (audio.latency);
            processor->getOversampling().prepareToPlay (audio.sampleRate, blockSize, 1); // makes the menu again
        }
    }

    // In the state, but no parameters
    void selectedPresetChanged() override { stateChanged(); }
    void stateChanged()
    {
        processor->updateHostDisplay (juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged (true));
    }

    wclap_juce::FileSync files { getPresetFolder() };
    juce::AudioBuffer<float> samples;
    bool filesReceived = false, isLate = false, userResized = false;
    int lastWidth = 0, lastHeight = 0;
    double startTime = -1.0;
};

std::unique_ptr<juce::ScopedJuceInitialiser_GUI> juceInitialiser;
App* app = nullptr;
} // namespace

extern "C"
{
    EMSCRIPTEN_KEEPALIVE void wclap_ui_set_screen (int width, int height)
    {
        juce::webclap::setScreenSize (width, height);
    }

    EMSCRIPTEN_KEEPALIVE int wclap_ui_init (double pixelRatio)
    {
        if (app != nullptr)
            return 1;

        juce::webclap::registerFont (WebFonts::DejaVuSans_ttf, (size_t) WebFonts::DejaVuSans_ttfSize, true);
        juce::webclap::registerFont (WebFonts::DejaVuSansBold_ttf, (size_t) WebFonts::DejaVuSansBold_ttfSize);
        juce::webclap::setDesktop (16, 16, pixelRatio);

        juceInitialiser = std::make_unique<juce::ScopedJuceInitialiser_GUI>();
        app = new App (pixelRatio);
        app->start();
        return 1;
    }

    /** Returns the number of dirty rectangles to copy to the canvas. */
    EMSCRIPTEN_KEEPALIVE int wclap_ui_frame (double timeMs) { return app != nullptr ? app->frame (timeMs) : 0; }

    EMSCRIPTEN_KEEPALIVE void wclap_ui_set_desktop (int width, int height, double pixelRatio)
    {
        if (app != nullptr)
            app->pixelRatio = pixelRatio;

        juce::webclap::setDesktop (width, height, pixelRatio);
    }

    EMSCRIPTEN_KEEPALIVE const uint8_t* wclap_ui_framebuffer() { return juce::webclap::getFramebuffer(); }
    EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_width() { return juce::webclap::getFramebufferWidth(); }
    EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_height() { return juce::webclap::getFramebufferHeight(); }

    /** x, y, width, height per rectangle, physical pixels. */
    EMSCRIPTEN_KEEPALIVE const int* wclap_ui_dirty_rects()
    {
        return reinterpret_cast<const int*> (juce::webclap::getDirtyRects().data());
    }

    EMSCRIPTEN_KEEPALIVE void wclap_ui_mouse (int type, float x, float y, int buttons, int modifiers)
    {
        juce::webclap::mouse ((juce::webclap::MouseEventType) type, x, y, buttons, modifiers);
    }

    EMSCRIPTEN_KEEPALIVE int wclap_ui_wheel (float x, float y, float deltaX, float deltaY, int isSmooth, int modifiers)
    {
        return juce::webclap::wheel (x, y, deltaX, deltaY, isSmooth != 0, modifiers) ? 1 : 0;
    }

    EMSCRIPTEN_KEEPALIVE int wclap_ui_key (int isDown, int keyCode, int textCharacter, int modifiers)
    {
        return juce::webclap::key (isDown != 0, keyCode, (juce::juce_wchar) textCharacter, modifiers) ? 1 : 0;
    }

    EMSCRIPTEN_KEEPALIVE void wclap_ui_focus (int hasFocus) { juce::webclap::focus (hasFocus != 0); }

    EMSCRIPTEN_KEEPALIVE void wclap_ui_clipboard (const char* utf8)
    {
        juce::webclap::setClipboardText (juce::String::fromUTF8 (utf8));
    }

    /** A protocol frame from the DSP side (relayed by the host). */
    EMSCRIPTEN_KEEPALIVE void wclap_ui_receive (const uint8_t* data, int size)
    {
        if (app != nullptr)
            app->bridge->receive (data, (size_t) size);
    }

    /** Parameter list as JSON, for test hosts that have no DSP module to ask. Not part of the protocol. */
    EMSCRIPTEN_KEEPALIVE const char* wclap_ui_describe()
    {
        static std::string json;

        if (app == nullptr)
            return "[]";

        juce::Array<juce::var> list;

        for (auto* parameter : app->processor->getParameters())
        {
            auto* object = new juce::DynamicObject();
            object->setProperty ("id", (juce::int64) juce::webclap::ProcessorBridge::clapIdFor (*parameter));
            object->setProperty ("name", parameter->getName (64));
            object->setProperty ("value", parameter->getValue());
            object->setProperty ("text", parameter->getCurrentValueAsText());
            list.add (juce::var (object));
        }

        json = juce::JSON::toString (juce::var (list), true).toStdString();
        return json.c_str();
    }

    /** Display text for a normalised value, for the same test hosts. */
    EMSCRIPTEN_KEEPALIVE const char* wclap_ui_value_text (uint32_t clapId, double value)
    {
        static std::string text;

        if (app == nullptr)
            return "";

        if (auto* parameter = app->bridge->findParameter (clapId))
            text = parameter->getText ((float) value, 32).toStdString();
        else
            text.clear();

        return text.c_str();
    }
}
