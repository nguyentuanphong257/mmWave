#include "bandpass.h"
#include <math.h>

#define BP_PI 3.14159265358979323846

void Bandpass_Init(double f_low,
                   double f_high,
                   double fs,
                   double h[])
{
    int center = FIR_ORDER / 2;

    for (int k = 0; k < FIR_TAPS; k++)
    {
        int n = k - center;

        // Ideal bandpass filter
        if (n == 0)
        {
            h[k] = 2.0 * (f_high - f_low) / fs;
        }
        else
        {
            h[k] =
                (sin(2.0 * BP_PI * f_high * n / fs)
                - sin(2.0 * BP_PI * f_low * n / fs))
                / (BP_PI * n);
        }

        // Hamming window
        double w = 0.54 - 0.46 *
            cos(2.0 * BP_PI * k / FIR_ORDER);

        h[k] *= w;
    }
}


void Bandpass_Filter(const double input[],
                     double output[],
                     int N,
                     const double h[])
{
    int center = FIR_ORDER / 2;

    for (int t = 0; t < N; t++)
    {
        double sum = 0.0;

        for (int k = 0; k < FIR_TAPS; k++)
        {
            int index = t + center - k;

            if (index >= 0 && index < N)
            {
                sum += h[k] * input[index];
            }
        }

        output[t] = sum;
    }
}