#ifndef BANDPASS_H
#define BANDPASS_H

#define FIR_TAPS 401
#define FIR_ORDER (FIR_TAPS - 1)

void Bandpass_Init(double f_low,
                   double f_high,
                   double fs,
                   double h[]);

void Bandpass_Filter(const double input[],
                     double output[],
                     int N,
                     const double h[]);

#endif