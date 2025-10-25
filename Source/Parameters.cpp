/*
  ==============================================================================

    Parameters.cpp
    Created: 21 Oct 2025 9:47:42pm
    Author:  dkuzn

  ==============================================================================
*/

#include "Parameters.h"


template<typename T>
static void castParameter(juce::AudioProcessorValueTreeState& apvts,
    const juce::ParameterID& id, T& destination)
{
    destination = dynamic_cast<T>(apvts.getParameter(id.getParamID()));
    jassert(destination);  // parameter does not exist or wrong type
}

static juce::String stringFromDecibels(float value, int)
{
    return juce::String(value, 1) + " dB";
}

Parameters::Parameters(juce::AudioProcessorValueTreeState& apvts)
{
    castParameter(apvts, outputParamID, outputParam);
    castParameter(apvts, bypassParamID, bypassParam);
    castParameter(apvts, cabEnableParamID, cabEnableParam);
    castParameter(apvts, cabNormParamID, cabNormParam);

    update();
}

juce::AudioProcessorValueTreeState::ParameterLayout Parameters::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        outputParamID,
        "Output gain",
        juce::NormalisableRange<float> { -20.0f, 20.0f },
        0.0f,
        juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction(stringFromDecibels)
    ));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        bypassParamID, "Bypass", false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        cabEnableParamID, "Cab Enable", false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        cabNormParamID, "Cab normalize", true));


    return layout;
}

void Parameters::prepareToPlay(double sampleRate) noexcept
{
    double duration = 0.02;
    outputSmoother.reset(sampleRate, duration);
}

void Parameters::reset() noexcept
{
    output = 0.0f;
    outputSmoother.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outputParam->get()));
}

void Parameters::update() noexcept
{
    outputSmoother.setTargetValue(juce::Decibels::decibelsToGain(outputParam->get()));

    bypassed = bypassParam->get();
    cabEnabled = cabEnableParam->get();
    cabNorm = cabNormParam->get();
}

void Parameters::smoothen() noexcept
{
    output = outputSmoother.getNextValue();
}

