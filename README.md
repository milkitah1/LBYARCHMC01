# Grayscale Image Conversion: uint8 → double (C + x86-64 Assembly)

**Names:** John Lloyd Sunga, Israel Lim 
**Course and Section:** LBYARCH S30B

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

## Video demonstration

[Watch: source code, compilation and execution](https://youtu.be/pcSGomjoWZc)

## Execution time

Each image size was timed **30 times** with random pixel values and the average is shown. One extra warm-up call is made before timing and is not counted. Times are measured with `QueryPerformanceCounter`.

The C version (`imgCvtGrayIntToDouble_C`, the same loop written in C) was timed the same way, for comparison.

**Test machine:** AMD Ryzen 7 5700G, Windows 10, Visual Studio x64 **Debug** build.

The program was run three times (with user input 10 × 10, 100 × 100 and 1000 × 1000). Every run times all three sizes, so each size was measured three times. The table below is the mean of those three runs:

| Image size (height × width) | Pixels | ASM average time | ASM time per pixel | C average time | C time per pixel | Correctness |
|---|---:|---:|---:|---:|---:|:---:|
| 10 × 10 | 100 | 0.000112 ms | 1.12 ns | 0.000135 ms | 1.35 ns | PASS (0 errors) |
| 100 × 100 | 10,000 | 0.012132 ms | 1.21 ns | 0.012070 ms | 1.21 ns | PASS (0 errors) |
| 1000 × 1000 | 1,000,000 | 1.025516 ms | 1.03 ns | 2.861055 ms | 2.86 ns | PASS (0 errors) |

Results of each run (average of 30 calls each):

| Run (input size) | Size timed | ASM time | C time |
|---|---|---:|---:|
| Run 1 (10 × 10) | 10 × 10 | 0.000117 ms | 0.000153 ms |
| | 100 × 100 | 0.010983 ms | 0.013117 ms |
| | 1000 × 1000 | 1.051153 ms | 3.004360 ms |
| Run 2 (100 × 100) | 10 × 10 | 0.000107 ms | 0.000130 ms |
| | 100 × 100 | 0.009763 ms | 0.012003 ms |
| | 1000 × 1000 | 1.011787 ms | 2.715897 ms |
| Run 3 (1000 × 1000) | 10 × 10 | 0.000113 ms | 0.000123 ms |
| | 100 × 100 | 0.015650 ms | 0.011090 ms |
| | 1000 × 1000 | 1.013607 ms | 2.862907 ms |

## Performance analysis

- **The time grows linearly with the number of pixels.** Going from 100 to 10,000 to 1,000,000 pixels (×100 each step), the ASM time goes from about 0.0001 ms to 0.01 ms to 1 ms, also about ×100 each step. The time per pixel stays at about **1–1.2 ns** for all three sizes. This is expected, since the function does the same fixed amount of work for every pixel: one load, one convert, one divide and one store.

- **The 10 × 10 case is too small to measure precisely.** 100 pixels take about 0.1 µs, which is close to the resolution of the timer (`QueryPerformanceCounter` ticks every 100 ns on this machine), so the 10 × 10 numbers are only a rough estimate. The 100 × 100 and 1000 × 1000 results are more reliable.

- **The cost per pixel is mostly the `DIVSD` instruction.** Floating-point division is one of the slowest scalar SSE instructions. At about 1 ns per pixel (roughly 4 clock cycles at ~4 GHz), the loop runs about as fast as the CPU can issue one `DIVSD` after another. Because `PXOR XMM0, XMM0` clears the register before each `CVTSI2SD`, each pixel's work does not depend on the previous pixel, so the CPU can overlap consecutive iterations.

- **Small sizes are sensitive to background activity.** In Run 3 the 100 × 100 ASM time (0.015650 ms) was much slower than in Runs 1 and 2 (about 0.010 ms), and slower than C in that same run. A job that only takes about 10 µs can easily be slowed down by the operating system interrupting the program once during the measurement. This single value pulls the 100 × 100 ASM average up to the same level as C. In Runs 1 and 2, ASM was about 16–19% faster than C at 100 × 100.

- **ASM vs C.** For 10 × 10 and 100 × 100 the two are close, with ASM a bit faster in most runs. At 1000 × 1000 the ASM version is about **2.8× faster** (1.03 ms vs 2.86 ms), and it was faster in every run. In a Debug build the C compiler does no optimization, so the C loop keeps the counter in memory and reloads values every iteration, while the assembly keeps everything in registers. The gap shows most clearly at the largest size, where the 1 MB input and 8 MB output no longer fit in the faster caches and the extra memory traffic of the C loop matters more.

- **Possible improvement.** Since the divisor is always 255, multiplying by `1/255.0` with `MULSD` would be faster than `DIVSD`. The requirement here was to use scalar SIMD instructions, so packed instructions (which handle 2–4 pixels at once) were not used; they would be the next step for more speed.

## Correctness check

After the conversion, C compares every output pixel of the assembly function with the C result `in[k] / 255.0`. A pixel counts as an error if the two differ by more than `1e-12`. All sizes passed with **0 errors**.

### Program output screenshots

Each screenshot shows the input and output images, the correctness check, and the timing of all three sizes.

**Input 10 × 10**

![Program output for a 10 x 10 image](screenshots/output_10x10.png)

**Input 100 × 100** (only the top-left 10 × 10 corner is printed)

![Program output for a 100 x 100 image](screenshots/output_100x100.png)

**Input 1000 × 1000** (only the top-left 10 × 10 corner is printed)

![Program output for a 1000 x 1000 image](screenshots/output_1000x1000.png)
