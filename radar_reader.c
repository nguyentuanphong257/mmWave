#include "radar_reader.h"

int read_chirp(FILE *fp, int frame, int rx, int chirp, uint16_t adc[])
{
    if (frame < 0 || frame >= NUM_FRAMES)
        return 0;

    if (rx < 0 || rx >= NUM_RX)
        return 0;

    if (chirp < 0 || chirp >= CHIRPS_PER_FRAME)
        return 0;

    long sample_index =
        ((frame * NUM_RX + rx)
        * CHIRPS_PER_FRAME + chirp)
        * ADC_PER_CHIRP;

    long byte_offset =
        NPY_HEADER_SIZE +
        sample_index * sizeof(uint16_t);

    if (fseek(fp, byte_offset, SEEK_SET) != 0)
        return 0;

    size_t count = fread(
        adc,
        sizeof(uint16_t),
        ADC_PER_CHIRP,
        fp
    );

    return count == ADC_PER_CHIRP;
}