/*
 * Grayscale image conversion: uint8 (0..255) -> double (0..1)
 * C handles input, memory allocation, output, timing and correctness checking.
 * The conversion itself is done by imgCvtGrayIntToDouble() in x86-64 assembly.
 */
#define _CRT_SECURE_NO_WARNINGS   /* lets Visual Studio accept scanf */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <windows.h>

#define RUNS 30

extern void imgCvtGrayIntToDouble(long long n, const unsigned char* in, double* out);

/* C reference implementation used only for the correctness check */
static void imgCvtGrayIntToDouble_C(long long n, const unsigned char* in, double* out)
{
    long long k;
    for (k = 0; k < n; k++)
        out[k] = in[k] / 255.0;
}

/* Compare ASM output to C reference; returns number of mismatches */
static long long checkCorrectness(long long n, const unsigned char* in, const double* out)
{
    long long k, errors = 0;
    for (k = 0; k < n; k++) {
        double expected = in[k] / 255.0;
        if (fabs(out[k] - expected) > 1e-12)
            errors++;
    }
    return errors;
}

#define MAX_PRINT 10   /* large images: only the top-left 10x10 corner is printed */

static void printIntImage(int height, int width, const unsigned char* img)
{
    int r, c;
    int rows = height < MAX_PRINT ? height : MAX_PRINT;
    int cols = width < MAX_PRINT ? width : MAX_PRINT;
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++)
            printf("%3d%s", img[(long long)r * width + c], c == cols - 1 ? "" : ", ");
        printf("%s\n", cols < width ? " ..." : "");
    }
    if (rows < height) printf("...\n");
}

static void printImage(int height, int width, const double* img)
{
    int r, c;
    int rows = height < MAX_PRINT ? height : MAX_PRINT;
    int cols = width < MAX_PRINT ? width : MAX_PRINT;
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++)
            printf("%.2f%s", img[(long long)r * width + c], c == cols - 1 ? "" : " ");
        printf("%s\n", cols < width ? " ..." : "");
    }
    if (rows < height) printf("...\n");
}

/* Reads one integer, tolerating commas/whitespace between values */
static int readInt(int* v)
{
    if (scanf(" %d", v) != 1) return 0;
    scanf(" ,");
    return 1;
}

static void benchmark(int height, int width)
{
    long long n = (long long)height * width, k, errors;
    unsigned char* in = (unsigned char*)malloc((size_t)n);
    double* out = (double*)malloc((size_t)n * sizeof(double));
    double* outC = (double*)malloc((size_t)n * sizeof(double));
    LARGE_INTEGER freq, t0, t1;
    double totalMs = 0.0, totalMsC = 0.0;
    int run;

    if (!in || !out || !outC) {
        printf("%dx%d: memory allocation failed\n", height, width);
        free(in); free(out); free(outC);
        return;
    }

    for (k = 0; k < n; k++)
        in[k] = (unsigned char)(rand() % 256);

    QueryPerformanceFrequency(&freq);
    imgCvtGrayIntToDouble(n, in, out);           /* warm-up (not timed) */
    for (run = 0; run < RUNS; run++) {
        QueryPerformanceCounter(&t0);
        imgCvtGrayIntToDouble(n, in, out);
        QueryPerformanceCounter(&t1);
        totalMs += (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart;
    }

    /* same measurement for the C version, for comparison */
    imgCvtGrayIntToDouble_C(n, in, outC);         /* warm-up (not timed) */
    for (run = 0; run < RUNS; run++) {
        QueryPerformanceCounter(&t0);
        imgCvtGrayIntToDouble_C(n, in, outC);
        QueryPerformanceCounter(&t1);
        totalMsC += (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart;
    }

    errors = checkCorrectness(n, in, out);
    printf("%4d x %-4d (%7lld px) | ASM: %10.6f ms (%5.3f ns/px) | C: %10.6f ms (%5.3f ns/px) | check: %s (%lld errors)\n",
        height, width, n,
        totalMs / RUNS, totalMs / RUNS * 1e6 / (double)n,
        totalMsC / RUNS, totalMsC / RUNS * 1e6 / (double)n,
        errors == 0 ? "PASS" : "FAIL", errors);

    if (height == 10) {
        printf("  sample (first row of 10x10) int   : ");
        for (k = 0; k < 10; k++) printf("%4d", in[k]);
        printf("\n  sample (first row of 10x10) double: ");
        for (k = 0; k < 10; k++) printf("%.2f ", out[k]);
        printf("\n");
    }

    free(in);
    free(out);
    free(outC);
}

int main(void)
{
    int height, width;
    long long n, k, errors;
    unsigned char* in;
    double* out, * ref;

    /* ---------- Part 1: user input ---------- */
    printf("Enter height and width: ");
    if (!readInt(&height) || !readInt(&width) || height <= 0 || width <= 0) {
        printf("Invalid size.\n");
        return 1;
    }
    n = (long long)height * width;
    in = (unsigned char*)malloc((size_t)n);
    out = (double*)malloc((size_t)n * sizeof(double));
    ref = (double*)malloc((size_t)n * sizeof(double));
    if (!in || !out || !ref) {
        printf("Memory allocation failed.\n");
        return 1;
    }

    /* random pixel values 0-255 (different every run) */
    srand((unsigned)time(NULL));
    for (k = 0; k < n; k++)
        in[k] = (unsigned char)(rand() % 256);

    printf("\nInput (random integer pixel values):\n");
    printIntImage(height, width, in);

    imgCvtGrayIntToDouble(n, in, out);

    printf("\nOutput (double float pixel values):\n");
    printImage(height, width, out);

    imgCvtGrayIntToDouble_C(n, in, ref);
    errors = 0;
    for (k = 0; k < n; k++)
        if (fabs(out[k] - ref[k]) > 1e-12) errors++;
    printf("Correctness check vs C reference: %s (%lld errors)\n", errors == 0 ? "PASS" : "FAIL", errors);

    free(in); free(out); free(ref);

    /* ---------- Part 2: timing with random images ---------- */
    printf("\nTiming imgCvtGrayIntToDouble, average of %d runs each, random pixel values:\n", RUNS);
    benchmark(10, 10);
    benchmark(100, 100);
    benchmark(1000, 1000);

    return 0;
}
