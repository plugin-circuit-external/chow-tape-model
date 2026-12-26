/*
    What the editor (ui.wasm) and the engine (module.wasm) exchange beside parameters, and states. Both sides hold
    a ChowtapeModelAudioProcessor. The editor's never plays: it is what the editor edits and shows.

        file     both           a preset of the user, see wclap_juce/file_sync.h. To the module when one is saved, loaded from a
                                file or deleted; back when a page opens
        files    module -> UI   empty: those were all of them
        size     UI -> module   Size of the editor, part of the state
        scope    module -> UI   f32: the output's samples since the last frame
        meters   module -> UI   Meters, while they change
        audio    module -> UI   Audio, when it changes

    Everything here runs on the main thread.
*/

#pragma once

#include "PluginProcessor.h"

#include <wclap_juce/file_sync.h>
#include <wclap_juce/protocol.h>

#include <cstring>

namespace chowtape_sync
{
enum Frame : uint8_t
{
    kFile = juce::webclap::protocol::firstPluginType,
    kFiles,
    kSize,
    kScope,
    kMeters,
    kAudio
};

struct Size
{
    int32_t width, height;
};

/** Levels, 1 is 0 dB. */
struct Meters
{
    float input, output, wow, flutter;
};

/** What the menus of the editor show and calculate with. */
struct Audio
{
    double sampleRate, bpm;
    int32_t numChannels, latency;
};

/** False if the frame is damaged. */
template <typename T>
bool read (const void* data, size_t size, T& value)
{
    static_assert (std::is_trivially_copyable_v<T>);
    if (size != sizeof (T))
        return false;
    std::memcpy (&value, data, sizeof (T));
    return true;
}

/** The folder PresetManager makes for the presets of the user. */
inline juce::File getPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("ChowdhuryDSP/ChowTape/Presets");
}
} // namespace chowtape_sync
