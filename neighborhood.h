#ifndef NEIGHBORHOOD_H
#define NEIGHBORHOOD_H

#include "window.h"

// Detection Range
#define R_START 1
#define R_END   7

// Neighborhood size
#define NEIGH_SIZE   7
#define NEIGH_RADIUS (NEIGH_SIZE / 2)

typedef struct
{
    int rmax;
    int start;
    int end;
    int length;

} Neighborhood;

int Find_Rmax(const Window *W);

void Build_Neighborhood(int rmax,
                        Neighborhood *N);

#endif