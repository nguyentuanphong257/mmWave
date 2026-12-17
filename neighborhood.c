#include "neighborhood.h"

int Find_Rmax(const Window *W)
{
    int rmax = R_START;
    double max_sum = -1.0;

    // Duyet cac bin trong Detection Range
    for (int r = R_START; r <= R_END; r++)
    {
        double sum = 0.0;

        // Tinh tong magnitude cua bin r
        for (int t = 0; t < W->length; t++)
        {
            sum += W->M[t][r];
        }

        // Tim bin co tong magnitude lon nhat
        if (sum > max_sum)
        {
            max_sum = sum;
            rmax = r;
        }
    }

    return rmax;
}


void Build_Neighborhood(int rmax,
                        Neighborhood *N)
{
    N->rmax = rmax;

    N->start = rmax - NEIGH_RADIUS;
    N->end   = rmax + NEIGH_RADIUS;

    // Loai bin 0 va cac bin am
    if (N->start < 1)
        N->start = 1;

    // Loai bin Nyquist va cac bin vuot gioi han
    if (N->end > NUM_BINS - 2)
        N->end = NUM_BINS - 2;

    N->length = N->end - N->start + 1;
}