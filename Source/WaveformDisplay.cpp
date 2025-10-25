/*
  ==============================================================================

    WaveformDisplay.cpp
    Created: 23 Oct 2025
    Author:  dkuzn

  ==============================================================================
*/

#include "WaveformDisplay.h"

WaveformDisplay::WaveformDisplay()
{
    updateGridFrequencies();
}

void WaveformDisplay::setData(const float* newData, uint32_t newSize, double newSampleRate)
{
    data = newData;
    size = newSize;
    sampleRate = newSampleRate;

    freqMax = static_cast<float>(sampleRate / 2.0);
    updateGridFrequencies();
    updateDynamicRange();
    repaint();
}

float WaveformDisplay::getLogNorm(float freq) const
{
    return std::log(freq / freqMin) / std::log(freqMax / freqMin);
}

void WaveformDisplay::updateGridFrequencies()
{
    gridFrequencies.clear();

    const std::vector<float> baseFreqs{ 20, 50, 100, 200, 500, 1000, 2000,
                                        5000, 10000, 20000, 40000 };

    for (auto f : baseFreqs)
        if (f >= freqMin && f <= freqMax)
            gridFrequencies.push_back(f);
}

void WaveformDisplay::updateDynamicRange()
{
    if (!data || size == 0)
        return;

    float maxMag = 0.0f;
    float minMag = std::numeric_limits<float>::max();

    for (uint32_t i = 0; i < size; ++i)
    {
        float val = data[i];
        if (val > 0.0f)
        {
            if (val > maxMag) maxMag = val;
            if (val < minMag) minMag = val;
        }
    }

    if (maxMag <= 0.0f)
    {
        minDB = -120.0f;
        maxDB = 0.0f;
        return;
    }

    float minValDB = 20.0f * std::log10(std::max(minMag, 1e-9f));
    float maxValDB = 20.0f * std::log10(maxMag);

    // Ustal zakres z małym marginesem
    minDB = std::floor(minValDB / 10.0f) * 10.0f - 10.0f;
    maxDB = std::ceil(maxValDB / 10.0f) * 10.0f + 10.0f;

    // Ogranicz rozsądnie
    minDB = juce::jlimit(-140.0f, -10.0f, minDB);
    maxDB = juce::jlimit(-60.0f, 20.0f, maxDB);
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    auto w = (float)getWidth();
    auto h = (float)getHeight();
    const float bottomMargin = 25.0f;
    const float plotHeight = h - bottomMargin;

    g.fillAll(juce::Colours::black);

    if (!data || size < 2)
        return;

    // --- Siatka pionowa (częstotliwości) ---
    for (float f : gridFrequencies)
    {
        float x = getLogNorm(f) * w;
        g.setFont(12.0f);
        g.setColour(juce::Colours::darkgrey);
        g.drawVerticalLine((int)x, 0.0f, plotHeight);

        g.setColour(juce::Colours::lightgrey);
        juce::String label = (f >= 1000.0f)
            ? juce::String(f / 1000.0f, 1) + " kHz"
            : juce::String((int)f) + " Hz";

        g.drawText(label, (int)x - 30, (int)plotHeight, 50, 16,
            juce::Justification::left);
    }

    // --- Siatka pozioma (oś Y w dB, adaptacyjna liczba linii) ---
    g.setFont(12.0f);
    g.setColour(juce::Colours::darkgrey);

    const float range = maxDB - minDB;
    float step = 10.0f;

    // ogranicz ilość poziomych linii (maks. 8)
    if (range / step > 8)
    {
        step = std::ceil(range / 8.0f / 10.0f) * 10.0f;
    }

    for (float db = std::ceil(minDB / step) * step; db <= maxDB; db += step)
    {
        float normY = juce::jmap(db, minDB, maxDB, 1.0f, 0.0f);
        float y = normY * plotHeight;

        g.setColour(juce::Colours::darkgrey);
        g.drawHorizontalLine((int)y, 0.0f, w);

        g.setColour(juce::Colours::lightgrey);
        g.drawText(juce::String((int)db) + " dB", 2, (int)y - 4, 50, 16, juce::Justification::left);
    }

    // --- Rysowanie wykresu (w dB) ---
    g.setColour(juce::Colours::lime);
    juce::Path waveform;

    int numPoints = (int)w;
    for (int px = 0; px < numPoints; ++px)
    {
        float normX = (float)px / (w - 1);
        float freq = freqMin * std::pow(freqMax / freqMin, normX);

        float idx = (freq - freqMin) / (freqMax - freqMin) * (size - 1);
        int i0 = juce::jlimit(0, (int)size - 1, (int)idx);
        int i1 = juce::jlimit(0, (int)size - 1, i0 + 1);
        float frac = idx - (float)i0;
        float val = data[i0] + frac * (data[i1] - data[i0]);

        float dB = (val > 0.0f) ? 20.0f * std::log10(val) : minDB;
        dB = juce::jlimit(minDB, maxDB, dB);

        float normY = juce::jmap(dB, minDB, maxDB, 1.0f, 0.0f);
        float y = normY * plotHeight;

        if (px == 0)
            waveform.startNewSubPath((float)px, y);
        else
            waveform.lineTo((float)px, y);
    }

    g.strokePath(waveform, juce::PathStrokeType(1.5f));
}
