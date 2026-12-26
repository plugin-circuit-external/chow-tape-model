/*
    The level of the last seconds, for the numbers in the scope. ffAudio's MagicLevelSource, which the editor is built with here,
    has only short windows.
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>

class RmsSource
{
public:
    void setupSource (double sampleRate, int windowMs)
    {
        chunkSize = std::max (1, juce::roundToInt (sampleRate * windowMs / 1000.0 / numChunks));
        chunks.assign (numChunks, 0.0);
        samplesInChunk = 0;
        chunk = 0;
        energy = 0.0;
        rms = 0.0f;
    }

    /** Audio thread: takes the first channel, the one that is shown. */
    void pushSamples (const juce::AudioBuffer<float>& buffer) noexcept
    {
        if (chunks.empty() || buffer.getNumChannels() == 0)
            return;

        const auto* samples = buffer.getReadPointer (0);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            energy += (double) samples[i] * (double) samples[i];
            if (++samplesInChunk < chunkSize)
                continue;

            chunks[chunk] = std::isfinite (energy) ? energy : 0.0;
            chunk = (chunk + 1) % numChunks;
            energy = 0.0;
            samplesInChunk = 0;

            auto sum = 0.0;
            for (const auto e : chunks)
                sum += e;
            rms = (float) std::sqrt (sum / ((double) chunkSize * numChunks));
        }
    }

    float getRMSvalue (int) const noexcept { return rms; }

    /** The editor's gets it from the module. */
    void setRMSvalue (float value) noexcept { rms = value; }

private:
    static constexpr int numChunks = 250;
    std::vector<double> chunks;
    int chunkSize = 1, samplesInChunk = 0, chunk = 0;
    double energy = 0.0;
    std::atomic<float> rms { 0.0f };
};
