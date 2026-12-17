#ifndef IQ_READER_H
#define IQ_READER_H

#include "window.h"

int read_iq_bin(FILE *fp, int range_bin, Complex S[]);

#endif