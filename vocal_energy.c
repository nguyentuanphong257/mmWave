#include "vocal_energy.h"
#include "bandpass.h"
#include "phase.h"
#include <math.h>

#define EPSILON 1e-12

static double h[NUM_BANDS][FIR_TAPS];


// Khoi tao 3 bo loc bandpass
void Vocal_Energy_Init(void)
{
    Bandpass_Init(80, 250, FS_SLOW, h[0]);

    Bandpass_Init(250, 500, FS_SLOW, h[1]);

    Bandpass_Init(500, 1000, FS_SLOW, h[2]);
}


// Tinh log energy cua mot tin hieu
static double Log_Energy(const double signal[],
                         int N)
{
    double energy = 0.0;

    for (int t = 0; t < N; t++)
    {
        energy += signal[t] * signal[t];
    }

    if (energy < EPSILON)
        energy = EPSILON;

    return log(energy);
}


// Tinh vector dac trung cua mot range bin
int Vocal_Energy(const Window *W,
                 int range_bin,
                 VocalFeature *F)
{
    if (W == NULL || F == NULL ||
        range_bin < 1 ||
        range_bin >= NUM_BINS - 1 ||
        W->length < 2 ||
        W->length > WINDOW_CHIRPS)
    {
        return 0;
    }

    Complex S[WINDOW_CHIRPS];

    double phi[WINDOW_CHIRPS];

    double dphi[WINDOW_CHIRPS - 1];

    double filtered[WINDOW_CHIRPS - 1];

    int N = W->length - 1;

    // Trich xuat IQ cua range bin
    for (int t = 0; t < W->length; t++)
    {
        S[t].I = W->IQ[t][range_bin][0];
        S[t].Q = W->IQ[t][range_bin][1];
    }

    // Tinh phase va phase difference
    Phase(S, phi, W->length);

    Phase_Difference(phi, dphi, W->length);

    // Kiem tra phase difference
    for (int t = 0; t < N; t++)
    {
        if (!isfinite(dphi[t]))
            return 0;
    }

    // Tinh log energy cua 3 dai tan
    for (int i = 0; i < NUM_BANDS; i++)
    {
        Bandpass_Filter(dphi, filtered, N, h[i]);

        F->x[i] = Log_Energy(filtered, N);
    }

    // Log energy cua tin hieu full-band
    F->x[3] = Log_Energy(dphi, N);

    return 1;
}