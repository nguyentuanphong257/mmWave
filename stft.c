#include "stft.h"
#include <fftw3.h>
#include <math.h>

#define STFT_PI 3.14159265358979323846

int STFT(const double signal[],
         int N,
         FILE *out)
{
    if (N < STFT_NFFT || signal == NULL || out == NULL)
        return 0;

    double input[STFT_NFFT];
    double window[STFT_NFFT];

    fftw_complex output[STFT_NUM_BINS];

    // So cua so STFT day du
    int num_segments =
        (N - STFT_NFFT) / STFT_HOP + 1;

    // Tao cua so Hann
    for (int n = 0; n < STFT_NFFT; n++)
    {
        window[n] = 0.5 *
            (1.0 - cos(2.0 * STFT_PI * n
            / (STFT_NFFT - 1)));
    }

    // Khoi tao FFTW plan
    fftw_plan plan = fftw_plan_dft_r2c_1d(
        STFT_NFFT,
        input,
        output,
        FFTW_ESTIMATE
    );

    if (plan == NULL)
        return 0;

    fprintf(out, "time,frequency,magnitude\n");

    // Duyet tung cua so STFT
    for (int m = 0; m < num_segments; m++)
    {
        int start = m * STFT_HOP;
        int valid = 1;

        // Nhan tin hieu voi cua so Hann
        for (int n = 0; n < STFT_NFFT; n++)
        {
            input[n] = signal[start + n] * window[n];

            if (!isfinite(input[n]))
                valid = 0;
        }

        // Thuc hien FFT
        if (valid)
            fftw_execute(plan);

        // Thoi gian tai tam cua so
        double time =
            (start + (STFT_NFFT - 1) / 2.0 + 1.0)
            / FS_SLOW;

        // Xuat pho cua cua so hien tai
        for (int k = 0; k < STFT_NUM_BINS; k++)
        {
            double frequency =
                (double)k * FS_SLOW / STFT_NFFT;

            double magnitude = NAN;

            if (valid)
            {
                magnitude = hypot(
                    output[k][0],
                    output[k][1]
                );
            }

            fprintf(out, "%.8f,%.8f,%.12g\n",
                    time, frequency, magnitude);
        }
    }

    fftw_destroy_plan(plan);

    return ferror(out) ? 0 : num_segments;
}