#ifndef RADAR_READER_H
#define RADAR_READER_H

#include <stdio.h>
#include <stdint.h>

#define NUM_FRAMES         3224
#define NUM_RX             1
#define CHIRPS_PER_FRAME   10
#define ADC_PER_CHIRP      184
#define NPY_HEADER_SIZE    2048

int read_chirp(
    FILE *fp,
    int frame,
    int rx,
    int chirp,
    uint16_t adc[]
);

#endif