#ifndef HIGHPASS_H
#define HIGHPASS_H

#define HP_CUTOFF 80.0

typedef struct
{
    double b0;
    double b1;
    double b2;

    double a1;
    double a2;

} Biquad;

void Highpass_Init(Biquad *F,
                   double fc,
                   double fs,
                   double Q);

void Biquad_Filter(const double input[],
                   double output[],
                   int N,
                   const Biquad *F);

int Highpass_Filter(const double input[],
                    double output[],
                    int N,
                    double fc,
                    double fs);

#endif