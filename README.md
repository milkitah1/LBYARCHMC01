# Grayscale Image Conversion: uint8 → double (C + x86-64 Assembly)

This program converts a grayscale image from **8-bit unsigned integer** pixels (0–255) to **double-precision float** pixels (0.0–1.0), using

$$f = \frac{i}{255}$$

where `i` is the integer pixel value and `f` is the double pixel value.

| Part | Responsibility | File |
|---|---|---|
| **C** | Reads height and width, allocates memory for the images, fills the input with random pixel values, prints the outputs, times the function and checks correctness | [`CInput.c`](LBYARCHMCO/LBYARCHMCO/CInput.c) |
| **x86-64 assembly** | `imgCvtGrayIntToDouble()` does the conversion from int pixels to double pixels | [`ConverterAsm.asm`](LBYARCHMCO/LBYARCHMCO/ConverterAsm.asm) |

The assembly function uses **scalar SIMD registers** (`XMM0`, `XMM1`) and **scalar SIMD floating-point instructions**:

| Instruction | Purpose |
|---|---|
| `MOVZX` | Loads one uint8 pixel and zero-extends it into `EAX` |
| `CVTSI2SD` | Converts the integer to a scalar double in `XMM0` |
| `DIVSD` | Divides it by 255.0 (kept in `XMM1`) |
| `MOVSD` | Stores the double result in the output array |

## How to build and run

**Requirements**
- Windows x64
- Visual Studio 2026 (platform toolset v145) with the "Desktop development with C++" workload
- NASM installed so that `C:\NASM\nasm.exe` exists

**Steps**
1. Open `LBYARCHMCO/LBYARCHMCO.slnx` in Visual Studio.
2. In the toolbar, select **Debug** and **x64**. Other configurations are not set up to assemble the `.asm` file.
3. Select **Build > Rebuild Solution**. NASM runs as a custom build step.
4. Press **Ctrl+F5** to run, then enter the height and width, for example `3 4`.

If NASM is installed somewhere else, right-click `ConverterAsm.asm` > **Properties** > **Custom Build Tool** > **General**, and change the path in **Command Line**.

## Execution time

Each image size was timed **30 times** with random pixel values and the average is shown. One extra warm-up call is made before timing and is not counted. Times are measured with `QueryPerformanceCounter`.

The C version (`imgCvtGrayIntToDouble_C`, the same loop written in C) was timed the same way, for comparison.

**Test machine:** AMD Ryzen 7 5700G, Windows 10, Visual Studio x64 **Debug** build.

| Image size (height × width) | Pixels | ASM average time | ASM time per pixel | C average time | C time per pixel | Correctness |
|---|---:|---:|---:|---:|---:|:---:|
| 10 × 10 | 100 | 0.000113 ms | 1.13 ns | 0.000117 ms | 1.17 ns | PASS (0 errors) |
| 100 × 100 | 10,000 | 0.009937 ms | 0.99 ns | 0.011100 ms | 1.11 ns | PASS (0 errors) |
| 1000 × 1000 | 1,000,000 | 1.005540 ms | 1.01 ns | 2.675873 ms | 2.68 ns | PASS (0 errors) |

The program was run three times and the results stayed close each time (1000 × 1000: ASM 1.006 – 1.019 ms, C 2.556 – 2.676 ms).

## Performance analysis

- **The time grows linearly with the number of pixels.** Going from 100 to 10,000 to 1,000,000 pixels (×100 each step), the ASM time goes from about 0.0001 ms to 0.01 ms to 1 ms, also about ×100 each step. The time per pixel stays at about **1 ns** for all three sizes. This is expected, since the function does the same fixed amount of work for every pixel: one load, one convert, one divide and one store.

- **The 10 × 10 case is too small to measure precisely.** 100 pixels take about 0.1 µs, which is close to the resolution of the timer (`QueryPerformanceCounter` ticks every 100 ns on this machine), so the 10 × 10 numbers are only a rough estimate. The 100 × 100 and 1000 × 1000 results are more reliable.

- **The cost per pixel is mostly the `DIVSD` instruction.** Floating-point division is one of the slowest scalar SSE instructions. At about 1 ns per pixel (roughly 4 clock cycles at ~4 GHz), the loop runs about as fast as the CPU can issue one `DIVSD` after another. Because `PXOR XMM0, XMM0` clears the register before each `CVTSI2SD`, each pixel's work does not depend on the previous pixel, so the CPU can overlap consecutive iterations.

- **ASM vs C.** For 10 × 10 and 100 × 100 the two are close (ASM is about 10% faster at 100 × 100). At 1000 × 1000 the ASM version is about **2.6× faster** (1.0 ms vs 2.6 ms). In a Debug build the C compiler does no optimization, so the C loop keeps the counter in memory and reloads values every iteration, while the assembly keeps everything in registers. The gap shows most clearly at the largest size, where the 1 MB input and 8 MB output no longer fit in the faster caches and the extra memory traffic of the C loop matters more.

- **Possible improvement.** Since the divisor is always 255, multiplying by `1/255.0` with `MULSD` would be faster than `DIVSD`. The requirement here was to use scalar SIMD instructions, so packed instructions (which handle 2–4 pixels at once) were not used; they would be the next step for more speed.

## Correctness check

After the conversion, C compares every output pixel of the assembly function with the C result `in[k] / 255.0`. A pixel counts as an error if the two differ by more than `1e-12`. All sizes passed with **0 errors**.

### Sample program output

![Program output with correctness check](screenshots/output.png)

Text of a sample run (input `3 4`):

```
Enter height and width: 3 x 4

Input (random integer pixel values):
  1,  92, 153,  38
 31,  10, 186, 130
 11, 130, 222, 180

Output (double float pixel values):
0.00 0.36 0.60 0.15
0.12 0.04 0.73 0.51
0.04 0.51 0.87 0.71
Correctness check vs C reference: PASS (0 errors)

Timing imgCvtGrayIntToDouble, average of 30 runs each, random pixel values:
  10 x 10   (    100 px) | ASM:   0.000113 ms (1.133 ns/px) | C:   0.000117 ms (1.167 ns/px) | check: PASS (0 errors)
  sample (first row of 10x10) int   :  224   3 150  21  96 216  86  91  57 135
  sample (first row of 10x10) double: 0.88 0.01 0.59 0.08 0.38 0.85 0.34 0.36 0.22 0.53
 100 x 100  (  10000 px) | ASM:   0.009937 ms (0.994 ns/px) | C:   0.011100 ms (1.110 ns/px) | check: PASS (0 errors)
1000 x 1000 (1000000 px) | ASM:   1.005540 ms (1.006 ns/px) | C:   2.675873 ms (2.676 ns/px) | check: PASS (0 errors)
```
