#include "phase.h"
#include <math.h>

void Phase(const Complex S[],
           double phi[], int N)
{
    for (int t = 0; t < N; t++)
    {
        if (S[t].I == 0.0 && S[t].Q == 0.0)
        {
            phi[t] = NAN;
        }
        else
        {
            phi[t] = atan2(S[t].Q, S[t].I);
        }
    }
}

void Phase_Difference(const double phi[],
                      double dphi[], int N)
{
    for (int t = 0; t < N - 1; t++)
    {
        double diff = phi[t + 1] - phi[t];

        // Xu ly phase wrapping
        if (diff > PI)
        {
            diff -= 2.0 * PI;
        }
        else if (diff < -PI)
        {
            diff += 2.0 * PI;
        }

        dphi[t] = diff;
    }
}