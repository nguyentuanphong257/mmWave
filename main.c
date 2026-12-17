#include <stdio.h>
#include <math.h>
#include <string.h>

#include "radar_reader.h"
#include "range_fft.h"
#include "window.h"
#include "iq_reader.h"
#include "phase.h"
#include "stft.h"
#include "neighborhood.h"
#include "vocal_energy.h"
#include "motion.h"
#include "highpass.h"

#define BIN_START 1
#define BIN_END   15

static Window W;
static Complex S[TOTAL_CHIRPS];
static double phi[TOTAL_CHIRPS];
static double dphi[TOTAL_CHIRPS - 1];


/*========================================
  BUOC 1: RANGE FFT TOAN BO RAW DATA
========================================*/

int Process_Range_FFT(const char *input_file)
{
    FILE *fp = fopen(input_file, "rb");

    if (fp == NULL)
    {
        printf("Khong mo duoc %s\n", input_file);
        return 0;
    }

    if (!Range_FFT_Init())
    {
        fclose(fp);
        return 0;
    }

    FILE *iq_file = fopen("range_iq.bin", "wb");
    FILE *mag_file = fopen("range_magnitude.bin", "wb");

    if (iq_file == NULL || mag_file == NULL)
    {
        if (iq_file) fclose(iq_file);
        if (mag_file) fclose(mag_file);

        fclose(fp);
        Range_FFT_Free();
        return 0;
    }

    uint16_t adc[ADC_PER_CHIRP];
    Complex X[NUM_BINS];

    double iq_row[2 * NUM_BINS];
    double magnitude[NUM_BINS];

    int total_chirps = 0;
    int status = 1;

    for (int frame = 0; frame < NUM_FRAMES; frame++)
    {
        for (int chirp = 0;
             chirp < CHIRPS_PER_FRAME; chirp++)
        {
            // Doc ADC
            if (!read_chirp(fp, frame, 0, chirp, adc))
            {
                status = 0;
                goto cleanup;
            }

            // Range FFT
            if (!Range_FFT(adc, X))
            {
                status = 0;
                goto cleanup;
            }

            // Tinh IQ va Magnitude
            for (int k = 0; k < NUM_BINS; k++)
            {
                iq_row[2*k] = X[k].I;
                iq_row[2*k + 1] = X[k].Q;

                magnitude[k] = hypot(X[k].I, X[k].Q);
            }

            // Ghi du lieu IQ
            if (fwrite(iq_row, sizeof(double),
                       2 * NUM_BINS, iq_file) != 2 * NUM_BINS)
            {
                status = 0;
                goto cleanup;
            }

            // Ghi du lieu magnitude
            if (fwrite(magnitude, sizeof(double),
                       NUM_BINS, mag_file) != NUM_BINS)
            {
                status = 0;
                goto cleanup;
            }

            total_chirps++;
        }
    }

cleanup:

    fclose(fp);

    if (fclose(iq_file) != 0)
        status = 0;

    if (fclose(mag_file) != 0)
        status = 0;

    Range_FFT_Free();

    printf("Da xu ly %d chirps\n", total_chirps);

    return status;
}


/*========================================
  BUOC 2: CHIA WINDOW
========================================*/

int Process_Window(void)
{
    FILE *iq_file = fopen("range_iq.bin", "rb");
    FILE *mag_file = fopen("range_magnitude.bin", "rb");

    if (iq_file == NULL || mag_file == NULL)
    {
        if (iq_file) fclose(iq_file);
        if (mag_file) fclose(mag_file);

        return 0;
    }

    printf("Tong so chirp: %d\n", TOTAL_CHIRPS);
    printf("So chirp/window: %d\n", WINDOW_CHIRPS);
    printf("So window day du: %d\n", NUM_WINDOWS);
    printf("So chirp con du: %d\n\n", REMAIN_CHIRPS);

    for (int i = 0; i < TOTAL_WINDOWS; i++)
    {
        if (!read_window(iq_file, mag_file, i, &W))
        {
            printf("Loi doc window %d\n", i);

            fclose(iq_file);
            fclose(mag_file);
            return 0;
        }

        printf("Window %2d: Chirp %5d -> %5d | Length = %d\n",
               i,
               W.start,
               W.start + W.length - 1,
               W.length);
    }

    fclose(iq_file);
    fclose(mag_file);

    return 1;
}


/*========================================
  BUOC 3: IQ VA PHASE DIFFERENCE
========================================*/

int Process_Phase(void)
{
    FILE *fp = fopen("range_iq.bin", "rb");

    if (fp == NULL)
    {
        printf("Khong mo duoc range_iq.bin\n");
        return 0;
    }

    for (int r = BIN_START; r <= BIN_END; r++)
    {
        // Trich xuat IQ
        if (!read_iq_bin(fp, r, S))
        {
            printf("Loi doc range bin %d\n", r);
            fclose(fp);
            return 0;
        }

        // Tinh phase
        Phase(S, phi, TOTAL_CHIRPS);

        // Tinh phase difference
        Phase_Difference(phi, dphi, TOTAL_CHIRPS);

        char filename[64];

        snprintf(filename, sizeof(filename),
                 "phase_bin_%02d.csv", r);

        FILE *out = fopen(filename, "w");

        if (out == NULL)
        {
            fclose(fp);
            return 0;
        }

        fprintf(out, "time,I,Q,phase,phase_diff\n");

        int invalid = 0;

        for (int t = 0; t < TOTAL_CHIRPS - 1; t++)
        {
            double time = (t + 1.0) / FS_SLOW;

            if (!isfinite(dphi[t]))
                invalid++;

            fprintf(out,
                    "%.7f,%.12f,%.12f,%.12f,%.12f\n",
                    time,
                    S[t + 1].I,
                    S[t + 1].Q,
                    phi[t + 1],
                    dphi[t]);
        }

        if (fclose(out) != 0)
        {
            fclose(fp);
            return 0;
        }

        printf("Bin %2d: Da xuat %s | Invalid: %d\n",
               r, filename, invalid);
    }

    fclose(fp);

    return 1;
}

int Process_STFT(void)
{
    static double signal[TOTAL_CHIRPS - 1];

    for (int r = BIN_START; r <= BIN_END; r++)
    {
        char input_name[64];
        char output_name[64];

        snprintf(input_name, sizeof(input_name),
                 "phase_bin_%02d.csv", r);

        snprintf(output_name, sizeof(output_name),
                 "stft_bin_%02d.csv", r);

        FILE *fp = fopen(input_name, "r");

        if (fp == NULL)
        {
            printf("Khong mo duoc %s\n", input_name);
            return 0;
        }

        char line[256];

        // Bo qua dong tieu de CSV
        if (fgets(line, sizeof(line), fp) == NULL)
        {
            fclose(fp);
            return 0;
        }

        int N = 0;

        double time, I, Q, phase, dphase;

        // Doc cot phase_diff tu CSV
        while (fgets(line, sizeof(line), fp) != NULL)
        {
            if (sscanf(line, "%lf,%lf,%lf,%lf,%lf",
                       &time, &I, &Q, &phase, &dphase) != 5
                || N >= TOTAL_CHIRPS - 1)
            {
                printf("Loi du lieu CSV\n");
                fclose(fp);
                return 0;
            }

            signal[N++] = dphase;
        }

        fclose(fp);

        if (N != TOTAL_CHIRPS - 1)
        {
            printf("Sai so luong mau bin %d\n", r);
            return 0;
        }

        FILE *out = fopen(output_name, "w");

        if (out == NULL)
            return 0;

        // Tinh STFT
        int segments = STFT(signal, N, out);

        int write_error = fclose(out);

        if (segments == 0 || write_error != 0)
        {
            printf("Loi STFT bin %d\n", r);
            return 0;
        }

        printf("Bin %2d: %d samples | %d segments | %s\n",
               r, N, segments, output_name);
    }

    return 1;
}

int Process_Neighborhood(void)
{
    FILE *iq_file = fopen("range_iq.bin", "rb");
    FILE *mag_file = fopen("range_magnitude.bin", "rb");
    FILE *out = fopen("neighborhood.csv", "w");

    if (!iq_file || !mag_file || !out)
    {
        if (iq_file) fclose(iq_file);
        if (mag_file) fclose(mag_file);
        if (out) fclose(out);

        return 0;
    }

    Neighborhood N;

    fprintf(out,
        "window,time_start,time_end,rmax,start,end,length\n");

    for (int i = 0; i < NUM_WINDOWS; i++)
    {
        // Doc window
        if (!read_window(iq_file, mag_file, i, &W))
        {
            fclose(iq_file);
            fclose(mag_file);
            fclose(out);

            return 0;
        }

        // Tim bin neo
        int rmax = Find_Rmax(&W);

        // Xay dung Neighborhood
        Build_Neighborhood(rmax, &N);

        // Hien thi ket qua
        printf("Window %2d | rmax = %d | Neighborhood: ",
               i, N.rmax);

        for (int r = N.start; r <= N.end; r++)
        {
            printf("%d ", r);
        }

        printf("\n");

        // Luu ket qua
        fprintf(out, "%d,%.4f,%.4f,%d,%d,%d,%d\n",
                i,
                (double)W.start / FS_SLOW,
                (double)(W.start + W.length) / FS_SLOW,
                N.rmax,
                N.start,
                N.end,
                N.length);
    }

    fclose(iq_file);
    fclose(mag_file);
    fclose(out);

    return 1;
}

int Process_Vocal_Energy(void)
{
    FILE *iq_file = fopen("range_iq.bin", "rb");
    FILE *mag_file = fopen("range_magnitude.bin", "rb");
    FILE *out = fopen("vocal_energy.csv", "w");

    if (!iq_file || !mag_file || !out)
    {
        if (iq_file) fclose(iq_file);
        if (mag_file) fclose(mag_file);
        if (out) fclose(out);

        return 0;
    }

    Neighborhood N;
    VocalFeature F;

    // Khoi tao 3 bo loc
    Vocal_Energy_Init();

    fprintf(out,
        "window,rmax,range_bin,x1,x2,x3,E\n");

    // Duyet tung window
    for (int i = 0; i < NUM_WINDOWS; i++)
    {
        if (!read_window(iq_file, mag_file, i, &W))
        {
            fclose(iq_file);
            fclose(mag_file);
            fclose(out);

            return 0;
        }

        // Tim rmax
        int rmax = Find_Rmax(&W);

        // Xay dung Neighborhood
        Build_Neighborhood(rmax, &N);

        printf("\nWindow %d | rmax = %d\n", i, rmax);

        // Duyet tung ung vien trong Neighborhood
        for (int r = N.start; r <= N.end; r++)
        {
            if (!Vocal_Energy(&W, r, &F))
            {
                printf("Invalid: Window %d, Bin %d\n",
                       i, r);

                fclose(iq_file);
                fclose(mag_file);
                fclose(out);

                return 0;
            }

            printf("Bin %d: %.4f %.4f %.4f %.4f\n",
                   r,
                   F.x[0],
                   F.x[1],
                   F.x[2],
                   F.x[3]);

            fprintf(out,
                    "%d,%d,%d,%.10f,%.10f,%.10f,%.10f\n",
                    i, rmax, r,
                    F.x[0],
                    F.x[1],
                    F.x[2],
                    F.x[3]);
        }
    }

    fclose(iq_file);
    fclose(mag_file);

    return fclose(out) == 0;
}

int Process_Motion_STFT(void)
{
    static Complex motion_signal[TOTAL_CHIRPS];

    FILE *fp = fopen("range_iq.bin", "rb");

    if (fp == NULL)
        return 0;

    if (!read_iq_bin(fp, MOTION_BIN, motion_signal))
    {
        fclose(fp);
        return 0;
    }

    fclose(fp);

    FILE *out = fopen("motion_stft.csv", "w");

    FILE *peak_file = fopen("motion_peak.csv", "w");

    FILE *filtered = fopen("motion_filtered.csv", "w");

    if (!out || !peak_file || !filtered)
    {
        if (out) fclose(out);
        if (peak_file) fclose(peak_file);
        if (filtered) fclose(filtered);

        return 0;
    }

    int segments = Motion_STFT(
        motion_signal,
        TOTAL_CHIRPS,
        out,
        peak_file,
        filtered
    );

    int err1 = fclose(out);
    int err2 = fclose(peak_file);
    int err3 = fclose(filtered);

    if (segments == 0 || err1 || err2 || err3)
        return 0;

    printf("Range bin: %d\n", MOTION_BIN);
    printf("STFT segments: %d\n", segments);
    printf("Delta: %.2f Hz\n", MOTION_DELTA);
    printf("Transition: %.2f Hz\n", MOTION_TRANSITION);

    printf("Motion filtering completed\n");

    return 1;
}

int Save_Motion_Phase(const Complex S[],
                      const char *phase_name,
                      const char *stft_name)
{
    static double phase[TOTAL_CHIRPS];

    static double dphase[TOTAL_CHIRPS - 1];

    // Tinh pha
    Phase(S, phase, TOTAL_CHIRPS);

    // Tinh Phase Difference
    Phase_Difference(
        phase,
        dphase,
        TOTAL_CHIRPS
    );

    // Luu Phase Difference
    FILE *fp = fopen(phase_name, "w");

    if (fp == NULL)
        return 0;

    fprintf(fp, "time,I,Q,phase,phase_diff\n");

    int invalid = 0;

    for (int t = 0; t < TOTAL_CHIRPS - 1; t++)
    {
        double time = (t + 1.0) / FS_SLOW;

        if (!isfinite(dphase[t]))
            invalid++;

        fprintf(fp,
                "%.8f,%.17g,%.17g,%.17g,%.17g\n",
                time,
                S[t + 1].I,
                S[t + 1].Q,
                phase[t + 1],
                dphase[t]);
    }

    if (fclose(fp) != 0)
        return 0;

    // STFT cua Phase Difference
    FILE *out = fopen(stft_name, "w");

    if (out == NULL)
        return 0;

    int segments = STFT(
        dphase,
        TOTAL_CHIRPS - 1,
        out
    );

    int err = fclose(out);

    printf("Invalid phase samples: %d\n", invalid);
    printf("STFT segments: %d\n", segments);

    return segments > 0 && err == 0;
}

int Process_Motion_ISTFT(void)
{
    static Complex original[TOTAL_CHIRPS];
    static Complex reconstructed[TOTAL_CHIRPS];

    // BUOC 1: Doc IQ goc cua bin 2
    FILE *fp = fopen("range_iq.bin", "rb");

    if (fp == NULL)
        return 0;

    if (!read_iq_bin(fp, MOTION_BIN, original))
    {
        fclose(fp);
        return 0;
    }

    fclose(fp);


    // BUOC 2: Kiem chung iSTFT chua loc
    fp = fopen("motion_stft.csv", "r");

    if (fp == NULL)
        return 0;

    int status = Motion_ISTFT(
        fp,
        reconstructed,
        TOTAL_CHIRPS
    );

    fclose(fp);

    if (!status)
    {
        printf("ISTFT verification failed\n");
        return 0;
    }


    // BUOC 3: Tinh sai so khoi phuc
    double max_error = 0.0;
    double error_energy = 0.0;
    double original_energy = 0.0;

    for (int t = 0; t < TOTAL_CHIRPS; t++)
    {
        double error_I =
            reconstructed[t].I - original[t].I;

        double error_Q =
            reconstructed[t].Q - original[t].Q;

        double error = hypot(error_I, error_Q);

        if (error > max_error)
            max_error = error;

        error_energy +=
            error_I * error_I +
            error_Q * error_Q;

        original_energy +=
            original[t].I * original[t].I +
            original[t].Q * original[t].Q;
    }

    double relative_error = sqrt(
        error_energy / fmax(original_energy, 1e-30)
    );

    printf("\n===== ISTFT VERIFICATION =====\n");

    printf("Maximum error: %.12e\n", max_error);

    printf("Relative RMS error: %.12e\n",
           relative_error);

    if (!isfinite(relative_error) ||
        relative_error > 1e-10)
    {
        printf("Reconstruction error too large\n");
        return 0;
    }


    // BUOC 4: ISTFT cua pho sau loc
    fp = fopen("motion_filtered.csv", "r");

    if (fp == NULL)
        return 0;

    status = Motion_ISTFT(
        fp,
        reconstructed,
        TOTAL_CHIRPS
    );

    fclose(fp);

    if (!status)
    {
        printf("Filtered ISTFT failed\n");
        return 0;
    }


    // BUOC 5: Phase Difference truoc xu ly
    printf("\n===== BEFORE DEMODULATION =====\n");

    if (!Save_Motion_Phase(
        original,
        "motion_phase_before.csv",
        "motion_phase_stft_before.csv"))
    {
        return 0;
    }


    // BUOC 6: Phase Difference sau xu ly
    printf("\n===== AFTER DEMODULATION =====\n");

    if (!Save_Motion_Phase(
        reconstructed,
        "motion_phase_after.csv",
        "motion_phase_stft_after.csv"))
    {
        return 0;
    }

    printf("\n===== ISTFT COMPLETED =====\n");

    return 1;
}

int Read_Phase_Difference(const char *filename,
                          double signal[],
                          int N)
{
    FILE *fp = fopen(filename, "r");

    if (fp == NULL)
        return 0;

    char line[256];

    double time, I, Q, phase, dphase;

    // Bo qua dong tieu de
    if (fgets(line, sizeof(line), fp) == NULL)
    {
        fclose(fp);
        return 0;
    }

    for (int n = 0; n < N; n++)
    {
        if (fgets(line, sizeof(line), fp) == NULL)
        {
            fclose(fp);
            return 0;
        }

        if (sscanf(line, "%lf,%lf,%lf,%lf,%lf",
                   &time, &I, &Q,
                   &phase, &dphase) != 5
            || !isfinite(dphase))
        {
            fclose(fp);
            return 0;
        }

        signal[n] = dphase;
    }

    // Kiem tra so mau trong file
    if (fgets(line, sizeof(line), fp) != NULL ||
        ferror(fp))
    {
        fclose(fp);
        return 0;
    }

    fclose(fp);

    return 1;
}

int Process_Highpass(void)
{
    const int N = TOTAL_CHIRPS - 1;

    static double input[TOTAL_CHIRPS - 1];
    static double output[TOTAL_CHIRPS - 1];

    const char *input_files[2] =
    {
        "motion_phase_before.csv",
        "motion_phase_after.csv"
    };

    const char *output_files[2] =
    {
        "highpass_phase_C.csv",
        "highpass_phase_D.csv"
    };

    const char *stft_files[2] =
    {
        "highpass_stft_C.csv",
        "highpass_stft_D.csv"
    };

    // Xu ly lan luot truong hop C va D
    for (int i = 0; i < 2; i++)
    {
        printf("\n===== CASE %c =====\n", 'C' + i);

        // Doc Phase Difference
        if (!Read_Phase_Difference(
                input_files[i], input, N))
        {
            printf("Loi doc %s\n", input_files[i]);
            return 0;
        }

        // High-pass Filtering
        if (!Highpass_Filter(input, output, N,
                             HP_CUTOFF, FS_SLOW))
        {
            printf("High-pass filtering failed\n");
            return 0;
        }

        // Luu tin hieu sau loc
        FILE *fp = fopen(output_files[i], "w");

        if (fp == NULL)
            return 0;

        fprintf(fp, "time,phase_diff\n");

        for (int n = 0; n < N; n++)
        {
            double time = (n + 1.0) / FS_SLOW;

            fprintf(fp, "%.8f,%.17g\n",
                    time, output[n]);
        }

        int write_error = ferror(fp);

        if (fclose(fp) != 0 || write_error)
            return 0;

        // STFT cua tin hieu sau loc
        FILE *out = fopen(stft_files[i], "w");

        if (out == NULL)
            return 0;

        int segments = STFT(output, N, out);

        int err = fclose(out);

        if (segments <= 0 || err != 0)
            return 0;

        printf("Input: %s\n", input_files[i]);

        printf("Cutoff frequency: %.1f Hz\n",
               HP_CUTOFF);

        printf("Samples: %d\n", N);

        printf("STFT segments: %d\n", segments);

        printf("Output: %s\n", output_files[i]);

        printf("STFT output: %s\n", stft_files[i]);
    }

    printf("\n===== HIGHPASS COMPLETED =====\n");

    return 1;
}

/*========================================
  MAIN
========================================*/

int main(int argc, char *argv[])
{
    if (argc > 1)
    {
        if (strcmp(argv[1], "--stft-only") == 0)
            return Process_STFT() ? 0 : 1;

        if (strcmp(argv[1], "--neighborhood-only") == 0)
            return Process_Neighborhood() ? 0 : 1;

        if (strcmp(argv[1], "--energy-only") == 0)
            return Process_Vocal_Energy() ? 0 : 1;

        if (strcmp(argv[1], "--motion-only") == 0)
            return Process_Motion_STFT() ? 0 : 1;

        if (strcmp(argv[1], "--istft-only") == 0)
            return Process_Motion_ISTFT() ? 0 : 1;
        if (strcmp(argv[1], "--highpass-only") == 0)
            return Process_Highpass() ? 0 : 1;
    }

    const char *input_file =
        (argc > 1) ? argv[1] : "radar.npy";

    printf("\n========== RANGE FFT ==========\n");

    if (!Process_Range_FFT(input_file))
        return 1;

    printf("\n========== WINDOW ==========\n");

    if (!Process_Window())
        return 1;

    printf("\n========== PHASE DIFFERENCE ==========\n");

    if (!Process_Phase())
        return 1;

    printf("\n========== STFT ==========\n");

    if (!Process_STFT())
        return 1;

    printf("\n========== NEIGHBORHOOD ==========\n");

    if (!Process_Neighborhood())
        return 1;

    printf("\n========== VOCAL ENERGY ==========\n");

    if (!Process_Vocal_Energy())
        return 1;    
    
    printf("\n========== COMPLETED ==========\n");

    return 0;
}