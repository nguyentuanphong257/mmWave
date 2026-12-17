#include "highpass.h"
#include <math.h>
#include <stddef.h>

#define HP_PI 3.14159265358979323846

// Khoi tao bo loc thong cao bac 2
void Highpass_Init(Biquad *F,
                   double fc,
                   double fs,
                   double Q)
{
    double K = tan(HP_PI * fc / fs);

    double norm = 1.0 /
        (1.0 + K / Q + K * K);

    F->b0 = norm;
    F->b1 = -2.0 * norm;
    F->b2 = norm;

    F->a1 = 2.0 * (K * K - 1.0) * norm;

    F->a2 = (1.0 - K / Q + K * K)
            * norm;
}


// Thuc hien bo loc bac 2
void Biquad_Filter(const double input[],
                   double output[],
                   int N,
                   const Biquad *F)
{
    if (N <= 0)
        return;

    double x1 = input[0];
    double x2 = input[0];

    double y1 = 0.0;
    double y2 = 0.0;

    for (int n = 0; n < N; n++)
    {
        double x0 = input[n];

        double y0 =
              F->b0 * x0
            + F->b1 * x1
            + F->b2 * x2
            - F->a1 * y1
            - F->a2 * y2;

        output[n] = y0;

        // Cap nhat cac mau qua khu
        x2 = x1;
        x1 = x0;

        y2 = y1;
        y1 = y0;
    }
}


// Butterworth High-pass Filter bac 4
int Highpass_Filter(const double input[],
                    double output[],
                    int N,
                    double fc,
                    double fs)
{
    if (input == NULL || output == NULL ||
        N <= 0 || !isfinite(fc) ||
        !isfinite(fs) || fs <= 0 ||
        fc <= 0 || fc >= fs / 2.0)
    {
        return 0;
    }

    for (int n = 0; n < N; n++)
    {
        if (!isfinite(input[n]))
            return 0;
    }

    Biquad F1;
    Biquad F2;

    // Khoi tao hai bo loc bac 2
    Highpass_Init(&F1, fc, fs, 0.541196100146197);

    Highpass_Init(&F2, fc, fs, 1.306562964876377);

    // Bo loc thu nhat
    Biquad_Filter(input, output, N, &F1);

    // Bo loc thu hai
    Biquad_Filter(output, output, N, &F2);

    for (int n = 0; n < N; n++)
    {
        if (!isfinite(output[n]))
            return 0;
    }

    return 1;
}