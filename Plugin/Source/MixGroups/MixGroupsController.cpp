#include "MixGroupsController.h"

using namespace MixGroupsConstants;

MixGroupsController::MixGroupsController (AudioProcessorValueTreeState& vts,
                                          AudioProcessor* proc) : vts (vts)
{
    // load parameters
    auto params = proc->getParameters();
    loadParameterList (params);
#if JUCE_WASM
    changes = std::vector<Change> ((size_t) paramList.size() + 1);
#endif

    // set up receiver
    sharedData->loadParameterList (paramList);
    sharedData->addListener (this);

    mixGroupParam = vts.getRawParameterValue (mixGroupParamID);
}

MixGroupsController::~MixGroupsController()
{
    sharedData->removeListener (this);
}

void MixGroupsController::createParameterLayout (chowdsp::Parameters& params)
{
    using namespace chowdsp::ParamUtils;
    emplace_param<chowdsp::ChoiceParameter> (params, mixGroupParamID, "Mix Group", StringArray ({ "N/A", "1", "2", "3", "4" }), 0);
}

void MixGroupsController::loadParameterList (Array<AudioProcessorParameter*>& params)
{
    // iterate over parameters
    for (auto* param : params)
    {
        auto paramWithID = dynamic_cast<AudioProcessorParameterWithID*> (param);

        if (paramWithID == nullptr)
            continue;

        auto paramID = paramWithID->paramID;
        vts.addParameterListener (paramID, this);

        if (paramID != mixGroupParamID)
            paramList.addIfNotAlreadyThere (paramID);
    }
}

#if JUCE_WASM
void MixGroupsController::parameterChanged (const String& parameterID, float)
{
    if (changes.empty())
        return;

    const auto isMixGroup = parameterID == mixGroupParamID;
    if (! isMixGroup && (int) mixGroupParam->load() == 0)
        return;

    const auto index = isMixGroup ? paramList.size() : paramList.indexOf (parameterID);
    if (index < 0)
        return;

    changes[(size_t) index].changed = true;
    anyChanged = true;
}

void MixGroupsController::update()
{
    if (! anyChanged.exchange (false))
        return;

    const auto mixGroup = (int) mixGroupParam->load();
    if (changes.back().changed.exchange (false))
    {
        sharedData->pluginGroupChanged (uuid.toString(), mixGroup);

        const auto numPluginsInGroup = mixGroup == 0 ? 0 : sharedData->getNumPluginsInGroup (mixGroup);
        if (numPluginsInGroup == 1) // I'm the only plugin in this group
            sharedData->copyPluginState (mixGroup, vts);
        else if (numPluginsInGroup > 1) // there are already plugins in this group: copy shared state to me
            for (const auto& paramID : paramList)
                applyFromGroup (paramID, sharedData->getParameter (paramID, mixGroup));

        for (auto& change : changes)
            change.changed = false;
        return;
    }

    for (int i = 0; i < paramList.size(); ++i)
    {
        auto& change = changes[(size_t) i];
        if (! change.changed.exchange (false) || mixGroup == 0)
            continue;

        const auto value = vts.getRawParameterValue (paramList[i])->load();
        if (change.fromGroup != value)
            sharedData->setParameter (paramList[i], mixGroup, value, uuid.toString());
        change.fromGroup.reset();
    }
}

void MixGroupsController::applyFromGroup (const String& paramID, float value)
{
    auto* param = vts.getParameter (paramID);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
    changes[(size_t) paramList.indexOf (paramID)].fromGroup = vts.getRawParameterValue (paramID)->load();
}
#else
void MixGroupsController::parameterChanged (const String& parameterID, float newValue)
{
    if (parameterID == lastParameterChanged) // I just changed this param, don't want to get stuck in an endless loop...
    {
        lastParameterChanged = String();
        return;
    }

    int mixGroup = (int) mixGroupParam->load();

    if (parameterID == mixGroupParamID) // mix group was changed
    {
        sharedData->pluginGroupChanged (uuid.toString(), mixGroup);

        if (mixGroup == 0)
            return;

        int numPluginsInGroup = sharedData->getNumPluginsInGroup (mixGroup);
        if (numPluginsInGroup == 1) // I'm the only plugin in this group
        {
            sharedData->copyPluginState (mixGroup, vts);
        }
        else if (numPluginsInGroup > 1) // there are already plugins in this group
        {
            // copy shared state to me
            for (const auto& paramID : paramList)
            {
                auto param = vts.getParameter (paramID);
                auto value = sharedData->getParameter (paramID, mixGroup);

                lastParameterChanged = paramID;
                param->setValueNotifyingHost (param->convertTo0to1 (value));
            }
        }

        return;
    }

    if (mixGroup == 0) // no mix group, don't bother sending
        return;

    if (! paramList.contains (parameterID)) // parameter is not in list
        return;

    sharedData->setParameter (parameterID, mixGroup, newValue, uuid.toString());
}

#endif

void MixGroupsController::mixGroupParamChanged (const String& paramID, int mixGroup, float value, String otherUuid)
{
    if (uuid == otherUuid) // this message came from me!
        return;

    // load parameter
    auto param = vts.getParameter (paramID);
    if (param == nullptr) // invalid parameter
        return;

    if (mixGroup != (int) mixGroupParam->load()) // received message does not apply to this mix group
        return;

    // set parameter value
#if JUCE_WASM
    applyFromGroup (paramID, value);
#else
    lastParameterChanged = paramID;
    param->setValueNotifyingHost (param->convertTo0to1 (value));
#endif
}
