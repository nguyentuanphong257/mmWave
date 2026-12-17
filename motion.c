#include "motion.h"
#include <fftw3.h>
#include <math.h>
#include <stdlib.h>

#define MOTION_PI 3.14159265358979323846

int Motion_STFT(const Complex S[],
                int N,
                FILE *out,
                FILE *peak_file,
                FILE *filtered)
{
    if (S == NULL || N <= 0 ||
        out == NULL || peak_file == NULL ||
        filtered == NULL)
    {
        return 0;
    }

    fftw_complex input[MOTION_NFFT];
    fftw_complex output[MOTION_NFFT];

    double window[MOTION_NFFT];

    int num_segments = (N - 1) / MOTION_HOP + 1;

    int activated_count = 0;

    // Tao Hann window
    for (int n = 0; n < MOTION_NFFT; n++)
    {
        window[n] = 0.5 *
            (1.0 - cos(2.0 * MOTION_PI * n
            / (MOTION_NFFT - 1)));
    }

    // Khoi tao Complex-to-Complex FFT
    fftw_plan plan = fftw_plan_dft_1d(
        MOTION_NFFT,
        input,
        output,
        FFTW_FORWARD,
        FFTW_ESTIMATE
    );

    if (plan == NULL)
        return 0;

    // Tieu de cac file CSV
    fprintf(out,
            "time,frequency,I,Q,magnitude\n");

    fprintf(filtered,
            "time,frequency,I,Q,magnitude\n");

    fprintf(peak_file,
            "time,f_peak,peak_magnitude,activated\n");

    // Duyet tung cua so STFT
    for (int m = 0; m < num_segments; m++)
    {
        int center = m * MOTION_HOP;

        int start = center - MOTION_NFFT / 2;

        // Lay IQ va nhan Hann window
        for (int n = 0; n < MOTION_NFFT; n++)
        {
            int index = start + n;

            if (index >= 0 && index < N)
            {
                if (!isfinite(S[index].I) ||
                    !isfinite(S[index].Q))
                {
                    fftw_destroy_plan(plan);
                    return 0;
                }

                input[n][0] = S[index].I * window[n];
                input[n][1] = S[index].Q * window[n];
            }
            else
            {
                // Zero-padding tai hai bien
                input[n][0] = 0.0;
                input[n][1] = 0.0;
            }
        }

        // Thuc hien Complex FFT
        fftw_execute(plan);

        double time = (double)center / FS_SLOW;

        double max_magnitude = -1.0;
        double f_peak = 0.0;

        // Tim Doppler Peak va xuat pho truoc loc
        for (int k = -MOTION_NFFT / 2;
                 k < MOTION_NFFT / 2;
                 k++)
        {
            int index =
                (k < 0) ? k + MOTION_NFFT : k;

            double frequency =
                (double)k * FS_SLOW / MOTION_NFFT;

            double I = output[index][0];
            double Q = output[index][1];

            double magnitude = hypot(I, Q);

            // Tim tan so co magnitude lon nhat
            if (magnitude > max_magnitude)
            {
                max_magnitude = magnitude;
                f_peak = frequency;
            }

            // Xuat pho IQ truoc loc
            fprintf(out,
                    "%.8f,%.8f,%.17g,%.17g,%.17g\n",
                    time, frequency,
                    I, Q, magnitude);
        }

        // Kiem tra dieu kien kich hoat bo loc
        int activated = fabs(f_peak) > MOTION_DELTA;

        if (activated)
            activated_count++;

        // Conditional Smoothed Band-stop Filter
        for (int k = -MOTION_NFFT / 2;
                 k < MOTION_NFFT / 2;
                 k++)
        {
            int index =
                (k < 0) ? k + MOTION_NFFT : k;

            double frequency =
                (double)k * FS_SLOW / MOTION_NFFT;

            double H = 1.0;

            if (activated)
            {
                H = Motion_Filter_Gain(frequency);
            }

            // Loc pho phuc IQ
            double I = output[index][0] * H;
            double Q = output[index][1] * H;

            double magnitude = hypot(I, Q);

            // Xuat pho IQ sau loc
            fprintf(filtered,
                    "%.8f,%.8f,%.17g,%.17g,%.17g\n",
                    time, frequency,
                    I, Q, magnitude);
        }

        // Luu Doppler Peak va trang thai bo loc
        fprintf(peak_file,
                "%.8f,%.8f,%.17g,%d\n",
                time,
                f_peak,
                max_magnitude,
                activated);
    }

    fftw_destroy_plan(plan);

    // Kiem tra loi ghi file
    if (ferror(out) ||
        ferror(peak_file) ||
        ferror(filtered))
    {
        return 0;
    }

    printf("Filter activated: %d/%d segments\n",
           activated_count, num_segments);

    return num_segments;
}

double Motion_Filter_Gain(double frequency)
{
    double f = fabs(frequency);

    if (f <= MOTION_DELTA)
    {
        return 0.0;
    }
    else if (f <= MOTION_DELTA + MOTION_TRANSITION)
    {
        return 0.5 *
            (1.0 - cos(MOTION_PI *
            (f - MOTION_DELTA) / MOTION_TRANSITION));
    }
    else
    {
        return 1.0;
    }
}

int Motion_ISTFT(FILE *fp,
                 Complex S[],
                 int N)
{
    if (fp == NULL || S == NULL || N <= 0)
        return 0;

    fftw_complex input[MOTION_NFFT];
    fftw_complex output[MOTION_NFFT];

    double window[MOTION_NFFT];

    // Mang chuan hoa Overlap-Add
    double *weight = calloc(N, sizeof(double));

    if (weight == NULL)
        return 0;

    int num_segments =
        (N - 1) / MOTION_HOP + 1;

    // Khoi tao tin hieu dau ra
    for (int t = 0; t < N; t++)
    {
        S[t].I = 0.0;
        S[t].Q = 0.0;
    }

    // Tao Hann window
    for (int n = 0; n < MOTION_NFFT; n++)
    {
        window[n] = 0.5 *
            (1.0 - cos(2.0 * MOTION_PI * n
            / (MOTION_NFFT - 1)));
    }

    // Khoi tao IFFT
    fftw_plan plan = fftw_plan_dft_1d(
        MOTION_NFFT,
        input,
        output,
        FFTW_BACKWARD,
        FFTW_ESTIMATE
    );

    if (plan == NULL)
    {
        free(weight);
        return 0;
    }

    char line[256];

    int status = 0;

    // Bo qua tieu de CSV
    if (fgets(line, sizeof(line), fp) == NULL)
        goto cleanup;

    // Duyet tung cua so STFT
    for (int m = 0; m < num_segments; m++)
    {
        int center = m * MOTION_HOP;

        int start = center - MOTION_NFFT / 2;

        // Doc pho phuc tu file CSV
        for (int k = -MOTION_NFFT / 2;
                 k < MOTION_NFFT / 2;
                 k++)
        {
            double time, frequency;
            double I, Q, magnitude;

            if (fgets(line, sizeof(line), fp) == NULL)
                goto cleanup;

            if (sscanf(line, "%lf,%lf,%lf,%lf,%lf",
                       &time, &frequency,
                       &I, &Q, &magnitude) != 5)
            {
                goto cleanup;
            }

            // Kiem tra thu tu du lieu
            double expected_time =
                (double)center / FS_SLOW;

            double expected_freq =
                (double)k * FS_SLOW / MOTION_NFFT;

            if (!isfinite(time) ||
                !isfinite(frequency) ||
                !isfinite(I) ||
                !isfinite(Q) ||
                fabs(time - expected_time) > 1e-6 ||
                fabs(frequency - expected_freq) > 1e-6)
            {
                goto cleanup;
            }

            // Dua ve thu tu FFTW
            int index =
                (k < 0) ? k + MOTION_NFFT : k;

            input[index][0] = I;
            input[index][1] = Q;
        }

        // Thuc hien IFFT
        fftw_execute(plan);

        // Weighted Overlap-Add
        for (int n = 0; n < MOTION_NFFT; n++)
        {
            int index = start + n;

            if (index >= 0 && index < N)
            {
                double I =
                    output[n][0] / MOTION_NFFT;

                double Q =
                    output[n][1] / MOTION_NFFT;

                S[index].I += I * window[n];
                S[index].Q += Q * window[n];

                weight[index] +=
                    window[n] * window[n];
            }
        }
    }

    // Kiem tra khong co du lieu thua
    if (fgets(line, sizeof(line), fp) != NULL ||
        ferror(fp))
    {
        goto cleanup;
    }

    // Chuan hoa tin hieu sau Overlap-Add
    for (int t = 0; t < N; t++)
    {
        if (weight[t] <= 1e-12)
            goto cleanup;

        S[t].I /= weight[t];
        S[t].Q /= weight[t];
    }

    status = 1;

cleanup:

    fftw_destroy_plan(plan);
    free(weight);

    return status;
}