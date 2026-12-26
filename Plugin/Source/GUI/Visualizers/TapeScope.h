#ifndef TAPESCOPE_H_INCLUDED
#define TAPESCOPE_H_INCLUDED

#include <JuceHeader.h>

#if JUCE_WASM
#include "RmsSource.h"
#endif

class TapeScope : public foleys::MagicOscilloscope
{
public:
    TapeScope() = default;
    ~TapeScope() override = default;

    enum AudioType
    {
        Input,
        Output,
    };

    void setNumChannels (int newNumChannels);
    void prepareToPlay (double sampleRate, int samplesPerBlockExpected) override;
    void pushSamplesIO (const AudioBuffer<float>& buffer, AudioType type);

#if ! CHOWTAPE_HEADLESS
    void createPlotPaths (Path& path, Path& filledPath, Rectangle<float> bounds, foleys::MagicPlotComponent& component) override;
#endif

#if JUCE_WASM
    float getLevel (AudioType type) const { return (type == Input ? inputSource : outputSource).getRMSvalue (0); }
    void setLevels (float input, float output)
    {
        inputSource.setRMSvalue (input);
        outputSource.setRMSvalue (output);
    }

private:
    using LevelSource = RmsSource;
#else
private:
    using LevelSource = foleys::MagicLevelSource;
#endif
    LevelSource inputSource;
    LevelSource outputSource;

    int numChannels = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeScope)
};

#endif // TAPESCOPE_H_INCLUDED
