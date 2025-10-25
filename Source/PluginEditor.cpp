/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
IRLoaderAudioProcessorEditor::IRLoaderAudioProcessorEditor (IRLoaderAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    outVolSlider.setSliderStyle(juce::Slider::LinearVertical);
    outVolSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    outVolSlider.setColour(juce::Slider::thumbColourId, juce::Colours::orange);
    outVolSlider.setColour(juce::Slider::trackColourId, juce::Colours::grey);
    addAndMakeVisible(outVolSlider);

    loadButton.setButtonText("Load IR");
    loadButton.onClick = [this]() {
        loadIRFile();
        };
    loadButton.setLookAndFeel(ButtonLookAndFeel::get());
    addAndMakeVisible(loadButton);

    previousButton.setButtonText("Prev");
    previousButton.onClick = [this]() {
        prevIR();
        };
    previousButton.setLookAndFeel(ButtonLookAndFeel::get());
    addAndMakeVisible(previousButton);

    nextButton.setButtonText("Next");
    nextButton.onClick = [this]() {
        nextIR();
        };
    nextButton.setLookAndFeel(ButtonLookAndFeel::get());
    addAndMakeVisible(nextButton);

    fileComboBox.onChange = [this]() {
        comboBoxChange();
        };
    fileComboBox.setLookAndFeel(ComboBoxLookAndFeel::get());
    addAndMakeVisible(fileComboBox);

    cabEnableButton.setButtonText("Enable");
    cabEnableButton.setClickingTogglesState(true);
    cabEnableButton.setLookAndFeel(ButtonLookAndFeel::get());
    addAndMakeVisible(cabEnableButton);

    cabNormButton.setButtonText("Normalize");
    cabNormButton.setClickingTogglesState(true);
    cabNormButton.setLookAndFeel(ButtonLookAndFeel::get());
    addAndMakeVisible(cabNormButton);

    auto bypassIcon = juce::ImageCache::getFromMemory(BinaryData::Bypass_png,
        BinaryData::Bypass_pngSize);
    bypassButton.setClickingTogglesState(true);
    bypassButton.setBounds(0, 0, 20, 20);
    bypassButton.setImages(
        false, true, true,
        bypassIcon, 1.0f, juce::Colours::white,
        bypassIcon, 1.0f, juce::Colours::white,
        bypassIcon, 1.0f, juce::Colours::grey,
        0.0f);
    addAndMakeVisible(bypassButton);

    addAndMakeVisible(waveformDisplay);

    waveformDisplay.setData(audioProcessor.cabSim.getIRMag(), audioProcessor.cabSim.getIRMagLength(), audioProcessor.cabSim.getSampleRate());

    restoreIRFile();

    setSize(700, 400);

    setLookAndFeel(&mainLF);
}

IRLoaderAudioProcessorEditor::~IRLoaderAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
    cabEnableButton.setLookAndFeel(nullptr);
    loadButton.setLookAndFeel(nullptr);
    previousButton.setLookAndFeel(nullptr);
    nextButton.setLookAndFeel(nullptr);
}

//==============================================================================
void IRLoaderAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);

    auto image = juce::ImageCache::getFromMemory(BinaryData::IRLogo_png, BinaryData::IRLogo_pngSize);

    int destWidth = image.getWidth();
    int destHeight = image.getHeight();
    g.drawImage(image,
        (getWidth() / 2) - (destWidth / 2), 10, destWidth, destHeight,
        0, 0, image.getWidth(), image.getHeight());

    image = juce::ImageCache::getFromMemory(BinaryData::dkLogo_png, BinaryData::dkLogo_pngSize);
    g.drawImage(image,
        getWidth() - image.getWidth(), getHeight() - image.getHeight(), image.getWidth(), image.getHeight(),
        0, 0, image.getWidth(), image.getHeight());
}

void IRLoaderAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    auto width = bounds.getWidth();
    auto height = bounds.getHeight();
    auto topMargin = 60;
    auto buttonWidth = 116;
    auto buttonHeight = 35;
    auto buttonMargin = 20;
    auto comboboxWidth = (buttonWidth * 5) + (buttonMargin * 4);
    auto comboboxHeight = 35;
    auto sliderHeigth = 180;
    auto sliderWidth = 50;

    bypassButton.setTopLeftPosition(bounds.getRight() - bypassButton.getWidth() - 10, 10);

    loadButton.setBounds(buttonMargin, topMargin, buttonWidth, buttonHeight);
    previousButton.setBounds((buttonMargin * 2) + buttonWidth, topMargin, buttonWidth, buttonHeight);
    nextButton.setBounds((buttonMargin * 3) + (buttonWidth * 2), topMargin, buttonWidth, buttonHeight);
    cabEnableButton.setBounds((buttonMargin * 4) + (buttonWidth * 3), topMargin, buttonWidth, buttonHeight);
    cabNormButton.setBounds((buttonMargin * 5) + (buttonWidth * 4), topMargin, buttonWidth, buttonHeight);

    fileComboBox.setBounds(buttonMargin, topMargin + buttonHeight + buttonMargin, comboboxWidth, comboboxHeight);

    outVolSlider.setBounds(700 - buttonMargin - sliderWidth, topMargin + (2 * buttonHeight) + (2 * buttonMargin), sliderWidth, sliderHeigth);

    waveformDisplay.setBounds(buttonMargin, topMargin + (2 * buttonHeight) + (2 * buttonMargin), (buttonWidth * 5) + (buttonMargin * 4) - sliderWidth - buttonMargin, sliderHeigth);
}

void IRLoaderAudioProcessorEditor::loadIRFile()
{
    auto startFolder = audioProcessor.apvts.state.getProperty("IR_folder").toString();
    juce::File startLocation = startFolder.isNotEmpty()
        ? juce::File(startFolder)
        : juce::File::getSpecialLocation(juce::File::userHomeDirectory);

    chooser = std::make_unique<juce::FileChooser>("Select IR file or folder...",
        startLocation,
        "*.wav");

    auto flags = juce::FileBrowserComponent::openMode
        | juce::FileBrowserComponent::canSelectFiles
        | juce::FileBrowserComponent::canSelectDirectories;

    chooser->launchAsync(flags, [this](const juce::FileChooser& fc)
        {
            auto chosen = fc.getResult();
            if (!chosen.exists())
                return;

            if (chosen.existsAsFile())
            {
                audioProcessor.cabSim.loadIR(chosen);
                waveformDisplay.setData(audioProcessor.cabSim.getIRMag(), audioProcessor.cabSim.getIRMagLength(), audioProcessor.cabSim.getSampleRate());
            }

            juce::File folder;
            if (chosen.isDirectory())
                folder = chosen;
            else
                folder = chosen.getParentDirectory();

            // znajdü wszystkie pliki wav w folderze
            juce::Array<juce::File> wavFiles;
            folder.findChildFiles(wavFiles, juce::File::findFiles, false, "*.wav");

            if (wavFiles.isEmpty())
                return;

            fileComboBox.clear();

            int selectedIndex = 0;
            for (int i = 0; i < wavFiles.size(); ++i)
            {
                const auto& f = wavFiles.getReference(i);
                fileComboBox.addItem(f.getFileName(), i + 1);

                if (f == chosen)
                    selectedIndex = i;
            }

            fileComboBox.setSelectedId(selectedIndex + 1, juce::dontSendNotification);

            audioProcessor.apvts.state.setProperty("IR_file", wavFiles[selectedIndex].getFullPathName(), nullptr);
            audioProcessor.apvts.state.setProperty("IR_folder", folder.getFullPathName(), nullptr);
        });
}

void IRLoaderAudioProcessorEditor::restoreIRFile()
{
    auto folderPath = audioProcessor.apvts.state.getProperty("IR_folder").toString();
    auto filePath = audioProcessor.apvts.state.getProperty("IR_file").toString();

    if (folderPath.isNotEmpty() && filePath.isNotEmpty())
    {
        juce::File folder(folderPath);
        juce::File file(filePath);

        if (folder.exists() && file.existsAsFile())
        {
            // WyczyúÊ i wype≥nij combobox plikami z folderu
            fileComboBox.clear();

            juce::Array<juce::File> wavFiles = folder.findChildFiles(
                juce::File::findFiles, false, "*.wav");

            for (auto& f : wavFiles)
                fileComboBox.addItem(f.getFileName(), fileComboBox.getNumItems() + 1);

            // ustaw zaznaczenie na zapamiÍtanym pliku
            fileComboBox.setText(file.getFileName(), juce::dontSendNotification);
        }
    }
}

void IRLoaderAudioProcessorEditor::comboBoxChange()
{
    auto selectedText = fileComboBox.getText();
    if (selectedText.isNotEmpty())
    {
        auto folderPath = audioProcessor.apvts.state.getProperty("IR_folder").toString();
        if (folderPath.isNotEmpty())
        {
            juce::File folder(folderPath);
            juce::File selectedFile = folder.getChildFile(selectedText);

            if (selectedFile.existsAsFile())
            {
                audioProcessor.cabSim.loadIR(selectedFile);
                waveformDisplay.setData(audioProcessor.cabSim.getIRMag(), audioProcessor.cabSim.getIRMagLength(), audioProcessor.cabSim.getSampleRate());
                audioProcessor.apvts.state.setProperty("IR_file", selectedFile.getFullPathName(), nullptr);
            }
        }
    }
}

void IRLoaderAudioProcessorEditor::nextIR()
{
    int currentIndex = fileComboBox.getSelectedItemIndex();

    if (currentIndex >= 0 && currentIndex < fileComboBox.getNumItems() - 1)
    {
        fileComboBox.setSelectedItemIndex(currentIndex + 1, juce::dontSendNotification);

        auto folderPath = audioProcessor.apvts.state.getProperty("IR_folder").toString();
        auto selectedText = fileComboBox.getText();

        if (folderPath.isNotEmpty() && selectedText.isNotEmpty())
        {
            juce::File folder(folderPath);
            juce::File selectedFile = folder.getChildFile(selectedText);

            if (selectedFile.existsAsFile())
            {
                audioProcessor.cabSim.loadIR(selectedFile);
                waveformDisplay.setData(audioProcessor.cabSim.getIRMag(), audioProcessor.cabSim.getIRMagLength(), audioProcessor.cabSim.getSampleRate());
                audioProcessor.apvts.state.setProperty("IR_file", selectedFile.getFullPathName(), nullptr);
            }
        }
    }
}

void IRLoaderAudioProcessorEditor::prevIR()
{
    int currentIndex = fileComboBox.getSelectedItemIndex();

    if (currentIndex > 0)
    {
        fileComboBox.setSelectedItemIndex(currentIndex - 1, juce::dontSendNotification);

        auto folderPath = audioProcessor.apvts.state.getProperty("IR_folder").toString();
        auto selectedText = fileComboBox.getText();

        if (folderPath.isNotEmpty() && selectedText.isNotEmpty())
        {
            juce::File folder(folderPath);
            juce::File selectedFile = folder.getChildFile(selectedText);

            if (selectedFile.existsAsFile())
            {
                audioProcessor.cabSim.loadIR(selectedFile);
                waveformDisplay.setData(audioProcessor.cabSim.getIRMag(), audioProcessor.cabSim.getIRMagLength(), audioProcessor.cabSim.getSampleRate());
                audioProcessor.apvts.state.setProperty("IR_file", selectedFile.getFullPathName(), nullptr);
            }
        }
    }
}

