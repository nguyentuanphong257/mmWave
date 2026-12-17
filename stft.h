#ifndef STFT_H
#define STFT_H

#include <stdio.h>
#include "window.h"

#define STFT_NFFT       512
#define STFT_HOP        128
#define STFT_NUM_BINS   (STFT_NFFT / 2 + 1)

int STFT(const double signal[],
         int N,
         FILE *out);

#endif