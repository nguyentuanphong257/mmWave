#include "iq_reader.h"

int read_iq_bin(FILE *fp, int range_bin, Complex S[])
{
    if (fp == NULL || S == NULL)
        return 0;

    if (range_bin < 0 || range_bin >= NUM_BINS)
        return 0;

    double iq_row[NUM_BINS * 2];

    // Quay ve dau file
    if (fseek(fp, 0, SEEK_SET) != 0)
        return 0;

    // Duyet toan bo chirp
    for (int t = 0; t < TOTAL_CHIRPS; t++)
    {
        // Doc 93 cap IQ cua mot chirp
        if (fread(iq_row, sizeof(double),
                  NUM_BINS * 2, fp) != NUM_BINS * 2)
        {
            return 0;
        }

        // Lay IQ cua range bin can khao sat
        S[t].I = iq_row[2 * range_bin];
        S[t].Q = iq_row[2 * range_bin + 1];
    }

    return 1;
}