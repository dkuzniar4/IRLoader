/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Parameters.h"
#include "LookAndFeel.h"
#include "WaveformDisplay.h"

//==============================================================================
/**
*/
class IRLoaderAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    IRLoaderAudioProcessorEditor (IRLoaderAudioProcessor&);
    ~IRLoaderAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    IRLoaderAudioProcessor& audioProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IRLoaderAudioProcessorEditor)

    juce::Slider outVolSlider;

    juce::ImageButton bypassButton;
    juce::TextButton loadButton;
    juce::TextButton previousButton;
    juce::TextButton nextButton;
    juce::TextButton cabEnableButton;
    juce::TextButton cabNormButton;

    juce::AudioProcessorValueTreeState::SliderAttachment outputAttachment{
        audioProcessor.apvts, outputParamID.getParamID(), outVolSlider
    };

    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttachment{
        audioProcessor.apvts, bypassParamID.getParamID(), bypassButton
    };

    juce::AudioProcessorValueTreeState::ButtonAttachment cabEnableAttachment{
        audioProcessor.apvts, cabEnableParamID.getParamID(), cabEnableButton
    };

    juce::AudioProcessorValueTreeState::ButtonAttachment cabNormAttachment{
        audioProcessor.apvts, cabNormParamID.getParamID(), cabNormButton
    };

    juce::ComboBox fileComboBox;
    std::unique_ptr<juce::FileChooser> chooser;

    WaveformDisplay waveformDisplay;

    void loadIRFile();
    void restoreIRFile();
    void comboBoxChange();
    void nextIR();
    void prevIR();

    MainLookAndFeel mainLF;
};
