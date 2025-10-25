/*
  ==============================================================================

    FFT.h
    Created: 21 Oct 2025 9:46:41pm
    Author:  dkuzn

  ==============================================================================
*/

#pragma once

#include "stdint.h"

class FFT
{
public:
    FFT();
    void FFT_process(float* Re, float* Im, uint32_t size);
    void IFFT_process(float* Re, float* Im, uint32_t size);
    void rectangularToPolar(float* Re, float* Im, float* Mag, float* Phase, uint32_t size);
    void polarToRectangular(float* Mag, float* Phase, float* Re, float* Im, uint32_t size);
    uint32_t calculateFFTWindow(uint32_t length);

private:

};
