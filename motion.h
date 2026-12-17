#ifndef MOTION_H
#define MOTION_H

#include "iq_reader.h"

#define MOTION_BIN         2
#define MOTION_NFFT        2048
#define MOTION_HOP         512

#define MOTION_DELTA       2.5
#define MOTION_TRANSITION  2.0

double Motion_Filter_Gain(double frequency);

int Motion_STFT(const Complex S[],
                int N,
                FILE *out,
                FILE *peak_file,
                FILE *filtered);

int Motion_ISTFT(FILE *fp,
                 Complex S[],
                 int N);

#endif