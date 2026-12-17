#include "window.h"

int read_window(FILE *iq_file,
                FILE *mag_file,
                int window_id,
                Window *W)
{
    if (window_id < 0 || window_id >= TOTAL_WINDOWS)
        return 0;

    // Xac dinh chirp bat dau
    W->start = window_id * WINDOW_CHIRPS;

    // Xac dinh so chirp trong window
    W->length = WINDOW_CHIRPS;

    if (W->start + W->length > TOTAL_CHIRPS)
    {
        W->length = TOTAL_CHIRPS - W->start;
    }

    // Vi tri byte bat dau cua window
    long iq_offset =
        (long)W->start * NUM_BINS * 2 * sizeof(double);

    long mag_offset =
        (long)W->start * NUM_BINS * sizeof(double);

    // Di chuyen den vi tri can doc
    if (fseek(iq_file, iq_offset, SEEK_SET) != 0)
        return 0;

    if (fseek(mag_file, mag_offset, SEEK_SET) != 0)
        return 0;

    // Doc du lieu IQ
    if (fread(W->IQ, sizeof(W->IQ[0]),
              W->length, iq_file) != (size_t)W->length)
        return 0;

    // Doc du lieu magnitude
    if (fread(W->M, sizeof(W->M[0]),
              W->length, mag_file) != (size_t)W->length)
        return 0;

    return 1;
}