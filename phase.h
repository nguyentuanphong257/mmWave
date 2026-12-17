#ifndef PHASE_H
#define PHASE_H

#include "iq_reader.h"

#define PI 3.14159265358979323846

void Phase(const Complex S[],
           double phi[], int N);

void Phase_Difference(const double phi[],
                      double dphi[], int N);

#endif