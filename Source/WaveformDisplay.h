/*
  ==============================================================================

    WaveformDisplay.h
    Created: 23 Oct 2025
    Author:  dkuzn

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

/**
 * Komponent JUCE do wyœwietlania wykresu magnitude (np. FFT)
 * w skali logarytmicznej czêstotliwoœci i osi Y w dB.
 */
class WaveformDisplay : public juce::Component
{
public:
    WaveformDisplay();

    /** Rysowanie komponentu. */
    void paint(juce::Graphics& g) override;

    /**
     * Ustawia dane magnitude oraz czêstotliwoœæ próbkowania.
     * @param newData wskaŸnik na tablicê wartoœci (magnitude)
     * @param newSize liczba próbek w tablicy
     * @param newSampleRate czêstotliwoœæ próbkowania (Hz)
     */
    void setData(const float* newData, uint32_t newSize, double newSampleRate);

private:
    const float* data = nullptr;
    uint32_t size = 0;
    double sampleRate = 44100.0;

    float freqMin = 20.0f;
    float freqMax = 20000.0f;

    float minDB = -120.0f;
    float maxDB = 0.0f;

    std::vector<float> gridFrequencies;

    /** Oblicza wspó³czynnik normalizacji logarytmicznej dla czêstotliwoœci. */
    float getLogNorm(float freq) const;

    /** Generuje siatkê czêstotliwoœci w zale¿noœci od zakresu. */
    void updateGridFrequencies();

    /** Aktualizuje zakres osi Y (minDB, maxDB) w oparciu o dane wejœciowe. */
    void updateDynamicRange();
};
