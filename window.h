#ifndef WINDOW_H
#define WINDOW_H

#include "range_fft.h"

#define FS_SLOW          10000
#define WINDOW_TIME      0.2
#define WINDOW_CHIRPS    (FS_SLOW / 5)

#define TOTAL_CHIRPS     (NUM_FRAMES * CHIRPS_PER_FRAME)

#define NUM_WINDOWS      (TOTAL_CHIRPS / WINDOW_CHIRPS)
#define REMAIN_CHIRPS    (TOTAL_CHIRPS % WINDOW_CHIRPS)

#define TOTAL_WINDOWS    (NUM_WINDOWS + (REMAIN_CHIRPS != 0))

typedef struct
{
    int start;
    int length;

    double IQ[WINDOW_CHIRPS][NUM_BINS][2];
    double M[WINDOW_CHIRPS][NUM_BINS];

} Window;

int read_window(FILE *iq_file,
                FILE *mag_file,
                int window_id,
                Window *W);

#endif