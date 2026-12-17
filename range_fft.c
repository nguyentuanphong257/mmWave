#include "range_fft.h"
#include <fftw3.h>

static double input[NFFT];
static fftw_complex output[NUM_BINS];
static fftw_plan plan = NULL;

int Range_FFT_Init(void)
{
    if (plan != NULL)
        return 1;

    plan = fftw_plan_dft_r2c_1d(
        NFFT,
        input,
        output,
        FFTW_ESTIMATE
    );

    return plan != NULL;
}

int Range_FFT(const uint16_t adc[], Complex X[])
{
    if (plan == NULL)
        return 0;

    for (int n = 0; n < NFFT; n++)
    {
        input[n] = (double)adc[n];
    }

    fftw_execute(plan);

    for (int k = 0; k < NUM_BINS; k++)
    {
        X[k].I = output[k][0];
        X[k].Q = output[k][1];
    }

    return 1;
}

void Range_FFT_Free(void)
{
    if (plan != NULL)
    {
        fftw_destroy_plan(plan);
        plan = NULL;
    }
}