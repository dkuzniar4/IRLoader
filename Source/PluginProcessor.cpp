/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
IRLoaderAudioProcessor::IRLoaderAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
    , params(apvts)
{
}

IRLoaderAudioProcessor::~IRLoaderAudioProcessor()
{
}

//==============================================================================
const juce::String IRLoaderAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool IRLoaderAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool IRLoaderAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool IRLoaderAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double IRLoaderAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int IRLoaderAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int IRLoaderAudioProcessor::getCurrentProgram()
{
    return 0;
}

void IRLoaderAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String IRLoaderAudioProcessor::getProgramName (int index)
{
    return {};
}

void IRLoaderAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void IRLoaderAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    if (sampleRate > 0 && samplesPerBlock > 0)
    {
        this->sampleRate = sampleRate;
        this->samplesPerBlock = samplesPerBlock;
    }
    else // default
    {
        this->sampleRate = 48000.0;
        this->samplesPerBlock = 64;
    }

    params.prepareToPlay(this->sampleRate);
    params.reset();
    params.update();

    auto filePath = apvts.state.getProperty("IR_file").toString();

    cabSim.init(this->sampleRate, this->samplesPerBlock);

    if (filePath.isNotEmpty())
    {
        juce::File file(filePath);

        if (file.existsAsFile())
        {
            cabSim.loadIR(file);
        }
    }
}

void IRLoaderAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool IRLoaderAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mono = juce::AudioChannelSet::mono();
    const auto stereo = juce::AudioChannelSet::stereo();
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainIn == mono && mainOut == mono) { return true; }

    return false;
}
#endif

void IRLoaderAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    params.update();

    cabSim.setEnable(params.cabEnabled);

    const float* inputData = buffer.getReadPointer(0);
    float* outputData = buffer.getWritePointer(0);

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        params.smoothen();

        float signal = inputData[sample];

        if (!params.bypassed)
        {
            cabSim.setNormalize(params.cabNorm);

            // ##### Cabinet #####
            signal = cabSim.process(signal);

            // ##### output #####
            signal *= params.output;

            outputData[sample] = signal;
        }
        else
        {
            outputData[sample] = signal;
        }
    }
}

//==============================================================================
bool IRLoaderAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* IRLoaderAudioProcessor::createEditor()
{
    return new IRLoaderAudioProcessorEditor (*this);
}

//==============================================================================
void IRLoaderAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    copyXmlToBinary(*apvts.copyState().createXml(), destData);
}

void IRLoaderAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml.get() != nullptr && xml->hasTagName(apvts.state.getType())) {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }

    prepareToPlay(this->sampleRate, this->samplesPerBlock);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new IRLoaderAudioProcessor();
}

juce::AudioProcessorParameter* IRLoaderAudioProcessor::getBypassParameter() const
{
    return params.bypassParam;
}
