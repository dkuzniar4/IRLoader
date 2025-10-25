/*
  ==============================================================================

    Resampler.h
    Created: 21 Oct 2025 9:46:31pm
    Author:  dkuzn

  ==============================================================================
*/

#pragma once
#include <cstdint>

class Resampler
{
public:
    // Funkcja zwraca nowy zresamplowany bufor w `dst` (zaalokowany przez new[])
    // U¿ytkownik musi potem zwolniæ pamiêæ: delete[] dst;
    static void resample(uint32_t srcSampleRate,
        uint32_t dstSampleRate,
        const float* src,
        uint32_t srcLength,
        float*& dst,
        uint32_t& dstLength);
};
