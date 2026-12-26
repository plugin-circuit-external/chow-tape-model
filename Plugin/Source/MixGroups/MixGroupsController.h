#ifndef MIXGROUPSCONTROLLER_H_INCLUDED
#define MIXGROUPSCONTROLLER_H_INCLUDED

#include "MixGroupsSharedData.h"

namespace MixGroupsConstants
{
constexpr int numMixGroups = 4;
const String mixGroupParamID = "mix_group";
} // namespace MixGroupsConstants

/** Class to control syncing parameters between multiple mix groups */
class MixGroupsController : private AudioProcessorValueTreeState::Listener,
                            private MixGroupsSharedData::Listener
{
public:
    MixGroupsController (AudioProcessorValueTreeState& vts, AudioProcessor* proc);
    ~MixGroupsController() override;

    static void createParameterLayout (chowdsp::Parameters& params);

    void parameterChanged (const String& parameterID, float newValue) override;
    void mixGroupParamChanged (const String& paramID, int mixGroup, float value, String otherUuid) override;

#if JUCE_WASM
    // parameterChanged is called by the audio thread, too, and may not wait or allocate there. It only notes what has changed.
    bool needsUpdate() const noexcept { return anyChanged; }
    /** Main thread. */
    void update();
#endif

private:
#if JUCE_WASM
    void applyFromGroup (const String& paramID, float value);

    struct Change
    {
        std::atomic<bool> changed { false };
        std::optional<float> fromGroup; // not sent back
    };
    std::vector<Change> changes; // one for each in paramList, and the mix group's
    std::atomic<bool> anyChanged { false };
#endif

    void loadParameterList (Array<AudioProcessorParameter*>& params);

    AudioProcessorValueTreeState& vts;
    std::atomic<float>* mixGroupParam = nullptr;
    Array<String> paramList;
    Uuid uuid;

    String lastParameterChanged = "";

    SharedResourcePointer<MixGroupsSharedData> sharedData;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixGroupsController)
};

#endif // MIXGROUPSCONTROLLER_H_INCLUDED
