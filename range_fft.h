#ifndef RANGE_FFT_H
#define RANGE_FFT_H

#include "radar_reader.h"

#define NFFT ADC_PER_CHIRP
#define NUM_BINS (NFFT / 2 + 1)

typedef struct
{
    double I;
    double Q;
} Complex;

int Range_FFT_Init(void);
int Range_FFT(const uint16_t adc[], Complex X[]);
void Range_FFT_Free(void);

#endif