#ifndef VOCAL_ENERGY_H
#define VOCAL_ENERGY_H

#include "window.h"

#define NUM_BANDS 3
#define NUM_FEATURES 4

typedef struct
{
    double x[NUM_FEATURES];

} VocalFeature;

void Vocal_Energy_Init(void);

int Vocal_Energy(const Window *W,
                 int range_bin,
                 VocalFeature *F);

#endif