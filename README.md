# contrast-af-cpp

Contrast-Detection Auto-Focus — a small, self-contained C++17 implementation of three classical
sharpness metrics, the same family of algorithms that underlie the contrast-AF
loop in mirrorless cameras and many compact action / drone cameras.

Given a folder of focus-bracketed images (a "focus stack"), the program scores
every frame with three independent metrics, picks the in-focus frame for each,
and exports a CSV that can be plotted to visualise the sharpness curve over the
focus sweep.

| | |
|---|---|
| Language     | C++17, ~370 LOC across 5 files |
| Dependencies | Single-header `stb_image.h` (public domain). No OpenCV. |
| Build        | One-line `g++` invocation, or CMake. |
| Platforms    | Windows (MinGW-w64), Linux, macOS. |

![Sharpness curves over a 9-frame synthetic focus bracket](results/sharpness_curves.png)

*All three metrics independently identify frame 4 (sigma = 0, the in-focus
frame) as the global maximum.*

---

## Why three metrics?

There is no single "best" sharpness metric — each has different behaviour with
respect to noise, low-light, low-texture surfaces, and aliasing. A real
auto-focus controller typically combines one of these scalars with a hill-climb
or hybrid search policy across the focus distance.

The implementation here is intentionally close to the original papers:

| Metric | Reference | Notes |
|---|---|---|
| **Variance of Laplacian** (VoL)        | Pech-Pacheco *et al.*, 2000 [^1]  | Robust default, widely used in OpenCV examples. |
| **Tenengrad**                          | Krotkov, 1988 [^2]                | Sum of squared Sobel gradient magnitudes. |
| **Sum-Modified Laplacian** (SML)       | Nayar & Nakagawa, 1994 [^3]       | Per-pixel ML rejected below a noise threshold. |

Convolutions are written from scratch (no external CV library) so the code
clearly shows what each metric is doing.

### Variance of the Laplacian

The 4-neighbour Laplacian kernel
$\nabla^2 \approx \begin{pmatrix} 0 & 1 & 0 \\ 1 & -4 & 1 \\ 0 & 1 & 0 \end{pmatrix}$
amplifies high-frequency content. A defocused image has had its high
frequencies attenuated by the lens point-spread function, so the
**variance of the Laplacian response** drops monotonically with defocus.

### Tenengrad

For each pixel we compute Sobel gradients $G_x$, $G_y$ and accumulate
$\sum (G_x^2 + G_y^2)$. This is essentially the energy in the first
derivative — sharper edges produce more energy.

### Sum-Modified Laplacian

Nayar & Nakagawa observed that the second-derivative components in $x$ and $y$
can partially cancel (e.g. on a saddle), suppressing the response on textured
surfaces. The *modified* Laplacian sums the **absolute** values

$$
\mathrm{ML}(x, y) = \big| 2I - I(x{-}d, y) - I(x{+}d, y) \big|
                 + \big| 2I - I(x, y{-}d) - I(x, y{+}d) \big|
$$

and only pixels with $\mathrm{ML} \geq T$ contribute to the sum, rejecting
sensor noise on smooth regions.

---

## Build

### Windows (MinGW-w64)

Install a MinGW-w64 distribution — the WinLibs UCRT build is recommended:

```sh
winget install -e --id=BrechtSanders.WinLibs.POSIX.UCRT
```

Then from the repository root:

```sh
build.bat
build\af_select.exe images --csv results/sharpness.csv --regions
```

### Linux / macOS

```sh
./build.sh
./build/af_select images --csv results/sharpness.csv --regions
```

### CMake

```sh
cmake -S . -B build
cmake --build build --config Release
```

---

## Usage

```text
af_select <image_folder> [--csv out.csv] [--regions]

  <image_folder>   Folder containing a focus bracket (JPEG / PNG / BMP / TGA / GIF).
  --csv FILE       Export per-image scores as CSV.
  --regions        Print a 3x3 region-wise sharpness map for the best frame.
```

Example output on the bundled synthetic focus stack:

```text
[AF] Analyzing 9 image(s) in images

  [ 1/9] focus_00_sigma06.0.jpg       800x600  10.6 ms
  ...
  [ 5/9] focus_04_sigma00.0.jpg       800x600  14.3 ms
  ...

+-----+----------------------------+--------------+--------------+--------------+
|  #  | Filename                   |  VarLapl.    |  Tenengrad   |  ModLapl.    |
+-----+----------------------------+--------------+--------------+--------------+
|   3 | focus_03_sigma01.5.jpg     |      132.53  |     8308.15  |        9.11  |
|   4 | focus_04_sigma00.0.jpg     |    96339.41* |   156071.41* |      210.97* |
|   5 | focus_05_sigma01.5.jpg     |      132.53  |     8308.15  |        9.11  |
+-----+----------------------------+--------------+--------------+--------------+

In-focus frame:
  Variance of Laplacian -> focus_04_sigma00.0.jpg
  Tenengrad             -> focus_04_sigma00.0.jpg
  Modified Laplacian    -> focus_04_sigma00.0.jpg
  Consensus across all metrics: index 4

=== 3x3 Region-Wise Sharpness Map (Variance of Laplacian) ===
Best frame: focus_04_sigma00.0.jpg

    103593.7   106076.4   103064.0
    106946.4   117865.0*  116117.8
     73145.8    73259.1    66717.2

  Peak region (active AF point): center
```

The full output is also captured in [`results/run_output.txt`](results/run_output.txt).

---

## Test methodology

Without expensive controlled-focus capture rigs it is difficult to ship a
reference focus bracket in a Git repository. The `scripts/synth_focus_stack.py`
helper generates a deterministic synthetic bracket so the algorithms can be
validated without external data:

* `peak` is the index of the in-focus (sharp) frame.
* For all other frames, Gaussian blur is applied with
  $\sigma_i = |i - \text{peak}| \cdot \text{step}$.
* The frame at `peak` therefore has $\sigma = 0$ and should win every metric.

```sh
python scripts/synth_focus_stack.py --out images -n 9 --peak 4 --step 1.5
```

The bracket can also be regenerated from any sharp source image
(`--input photo.jpg`) — for instance an image taken with a real camera and
chosen as ground truth.

To plot the curve in `results/sharpness.csv`:

```sh
python scripts/plot_sharpness.py results/sharpness.csv --out results/sharpness_curves.png
```

---

## Project structure

```text
contrast-af-cpp/
├── src/
│   ├── main.cpp           CLI driver: directory scan, table & CSV output
│   ├── image.hpp / .cpp   stb_image-based loader, returns 8-bit RGB(A) buffer
│   └── sharpness.hpp/.cpp Three metrics + 3x3 region map
├── third_party/
│   └── stb_image.h        Public-domain image loader (Sean Barrett)
├── scripts/
│   ├── synth_focus_stack.py    Deterministic focus-bracket generator
│   └── plot_sharpness.py       CSV → PNG visualisation
├── images/                Synthetic test focus bracket (9 frames)
├── results/               Reference run output, CSV, plot
├── CMakeLists.txt
├── build.bat / build.sh
└── README.md
```

---

## Possible extensions

Topics that would naturally extend this baseline toward a production AF system:

* **Hill-climb / coarse-to-fine search** instead of evaluating every frame.
  Saves on focus-motor travel time and is what real AF loops actually do.
* **Phase-detection AF (PDAF) simulation** by splitting masked sub-pixels,
  measuring disparity, and converting it to a defocus distance.
* **Region-of-interest selection** (face / eye / object detection) for
  multi-point AF — the 3x3 map is a placeholder for this.
* **Temporal smoothing & focus tracking** for video AF, where the sharpness
  signal is noisy frame-to-frame.
* **Deep-learning sharpness prediction** for low-texture / low-light scenes,
  trained against a contrast-metric ground truth on a focus-stack dataset.
* **Hardware integration**: replacing the JPEG loader with a streaming
  YUV ROI from an image sensor and porting the kernels to fixed-point or SIMD.

---

## References

[^1]: J. L. Pech-Pacheco, G. Cristóbal, J. Chamorro-Martínez, J. Fernández-Valdivia.
    *Diatom autofocusing in brightfield microscopy: a comparative study.*
    Proceedings of the 15th International Conference on Pattern Recognition, 2000.

[^2]: E. Krotkov. *Focusing.* International Journal of Computer Vision, 1(3):223–237, 1988.

[^3]: S. K. Nayar and Y. Nakagawa. *Shape from Focus.*
    IEEE Transactions on Pattern Analysis and Machine Intelligence, 16(8):824–831, 1994.

`stb_image.h` is by Sean Barrett and friends — public domain / MIT, see the
header for details.

## License

MIT.
