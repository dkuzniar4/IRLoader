/*
  ==============================================================================

    Parameters.h
    Created: 21 Oct 2025 9:47:42pm
    Author:  dkuzn

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>


const juce::ParameterID outputParamID{ "output", 1 };
const juce::ParameterID bypassParamID{ "bypass", 1 };
const juce::ParameterID cabEnableParamID{ "cabEnable", 1 };
const juce::ParameterID cabNormParamID{ "cabNorm", 1 };



class Parameters
{
public:
    Parameters(juce::AudioProcessorValueTreeState& apvts);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void prepareToPlay(double sampleRate) noexcept;
    void reset() noexcept;
    void update() noexcept;
    void smoothen() noexcept;

    float output = 0.0f; // dB
    bool bypassed = false;
    bool cabEnabled = true;
    bool cabNorm = true;


    juce::AudioParameterBool* bypassParam;
    juce::AudioParameterBool* cabEnableParam;
    juce::AudioParameterBool* cabNormParam;


private:

    juce::AudioParameterFloat* outputParam;
    juce::LinearSmoothedValue<float> outputSmoother;
};
