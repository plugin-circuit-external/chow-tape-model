/*
    What the processor uses of foleys_gui_magic, for module.wasm, which has no editor: the real classes bring JUCE's GUI with
    them. The editor has the real ones, its plots show what this side has collected (module.cpp). chowdsp::PluginBase doesn't know
    that they are here (JUCE_MODULE_AVAILABLE_foleys_gui_magic is off), so the processor has the MagicProcessorState itself.
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <memory>
#include <vector>

namespace foleys
{
class MagicPlotSource
{
public:
    virtual ~MagicPlotSource() = default;
    virtual void pushSamples (const juce::AudioBuffer<float>&) = 0;
    virtual void prepareToPlay (double, int) = 0;
    void resetLastDataFlag() noexcept {}

private:
    JUCE_DECLARE_WEAK_REFERENCEABLE (MagicPlotSource)
};

/** Keeps the last samples for the editor. */
class MagicOscilloscope : public MagicPlotSource
{
public:
    void prepareToPlay (double, int) override {}

    /** Audio thread: the average of all channels, as the original's. */
    void pushSamples (const juce::AudioBuffer<float>& buffer) noexcept override
    {
        const auto gain = 1.0f / (float) buffer.getNumChannels();
        auto position = writePosition.load (std::memory_order_relaxed);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            auto sum = 0.0f;
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                sum += buffer.getReadPointer (ch)[i] * gain;
            samples[position++ % size].store (sum, std::memory_order_relaxed);
        }

        writePosition.store (position, std::memory_order_release);
    }

    /** Main thread: what came since `position`, at most the last half of the buffer. */
    void read (juce::uint32& position, std::vector<float>& destination) const
    {
        const auto end = writePosition.load (std::memory_order_acquire);
        if (end - position > size / 2)
            position = end - size / 2;

        destination.clear();
        while (position != end)
            destination.push_back (samples[position++ % size].load (std::memory_order_relaxed));
    }

    juce::uint32 getPosition() const noexcept { return writePosition.load (std::memory_order_acquire); }

private:
    static constexpr juce::uint32 size = 1 << 15; // a power of two: the position overflows
    std::vector<std::atomic<float>> samples = std::vector<std::atomic<float>> (size);
    std::atomic<juce::uint32> writePosition { 0 };
};

class MagicGUIState
{
public:
    template <typename Object>
    Object* createAndAddObject (const juce::Identifier&)
    {
        auto object = std::make_shared<Object>();
        objects.push_back (object);
        return object.get();
    }

    void addBackgroundProcessing (MagicPlotSource*) {}

private:
    std::vector<std::shared_ptr<void>> objects;
};

class MagicProcessorState final : public MagicGUIState
{
public:
    MagicProcessorState (juce::AudioProcessor&, juce::AudioProcessorValueTreeState& stateToUse) : state (stateToUse) {}

    /** Part of the state, with the names of the original's: "plugin:is_stereo" is <properties><plugin is_stereo=…/></properties>. */
    juce::Value getPropertyAsValue (const juce::String& pathToProperty)
    {
        const auto path = juce::StringArray::fromTokens (pathToProperty, ":", "");
        auto node = state.state.getOrCreateChildWithName ("properties", nullptr);
        for (int i = 0; i < path.size() - 1; ++i)
            node = node.getOrCreateChildWithName (path[i], nullptr);
        return node.getPropertyAsValue (path[path.size() - 1], nullptr);
    }

    /** Part of the state, with the names of the original's. */
    void setLastEditorSize (int width, int height)
    {
        auto node = state.state.getOrCreateChildWithName ("last-size", nullptr);
        node.setProperty ("width", width, nullptr);
        node.setProperty ("height", height, nullptr);
    }

private:
    juce::AudioProcessorValueTreeState& state;
};
} // namespace foleys
