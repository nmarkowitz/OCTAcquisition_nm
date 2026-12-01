# julia_equivalency_testing

This harness makes the application's en-face maps match the Julia pipeline in
`C:\Users\Ayman\Documents\PSOCT_Julia\PSOCTRec-linc-human-system`, step 1 of
`bin/run_linc_human_system_legacy.jl`:

1. `spectral2complex(...; system_type = "LincHumanSystem")`
2. `extract_psoct_metrics(...; ["legacy"], AIP_DEPTH_PX = 30, 6.02f0, 1.3f0)`

`src/` is not changed.

- **The copies:** `DataProcessor.cpp/.h` and `MapProcessor.cpp/.h` here are copies of the `src/`
  working tree as of 2026-11-23, including its uncommitted changes. Every change is marked
  `julia_equivalency_testing` and sits behind a switch that is off by default.
- **New file:** `SurfacePlaneGuided.cpp/.h` is a port of Julia's surface finder.
- **The build:** `julia_equivalency_test.pro` compiles these copies in place of the `src/` ones
  and takes every other source from `src/` unchanged.
- **Porting:** to move the changes into the application later, diff each copy against `src/`.

| File | Purpose |
|---|---|
| `julia_equivalency_test.cpp` | Harness: raw `spectral_####.nii` (or a Julia complex volume) → DataProcessor → MapProcessor → maps |
| `DataProcessor.*`, `MapProcessor.*` | Modified copies |
| `SurfacePlaneGuided.*` | `find_surface_plane_guided` and its helpers, ported from `TissueMetrics.jl` |
| `build_and_run.bat` | Builds with qmake/nmake (Qt 5.15.2 MSVC, VS2022) and runs with the given arguments |
| `julia_reference_tile.jl` | Makes Julia's own maps and complex volume for one tile: jitter on (the real pipeline) and jitter off |
| `compare_maps.py` | Pixel-by-pixel comparison of two map folders (orientation as a circular difference); `--names julia` |

## Pipelines

`--pipeline legacy` runs the application unchanged, configured from the session JSON. Its maps
are bit-identical to the app's own saved maps (checked on tile 137).

`--pipeline julia` runs the Linc Julia pipeline.

### Up to the FFT (`spectral2complex`, DataProcessor copy)

| Step | Julia (LincHumanSystem preset) | Application (legacy) |
|---|---|---|
| Jitter | `align_jitter` | Per JSON. In Julia mode it is off by default, because `align_jitter` is not ported; `--jitter on` uses the app's own correction |
| Background | `mean(Float32.(Raw), dims=3)`: each A-line position over all B-scans, subtracted before resampling | Mean spectrum of the current B-scan |
| k resampling | `interp_kspace!`: linear with linear extrapolation, same knots for both channels | `LinInterp_Cache/Eval`; the last sample is pinned to the second-to-last knot |
| Calibration | `LincHumanSystem_calibration_20261001.json` (identical to the session JSON): the first N dispersion pairs for both channels | Session JSON, both halves |
| Channel 2 | Not reversed | Not reversed |
| FFT | Forward FFT, keeping bins 1:N/2 (bins 0..N/2−1), no autocorrelation cut, no z flip | Backward FFT, bins 1..N/2, rows flipped |

Julia mode keeps bins 0..N/2−1, so processed row r holds the Julia depth z = N/2 − r.

### After the FFT (`extract_psoct_metrics`, MapProcessor copy, `ProcessFrameJulia`)

Julia code path: the uncalibrated CPU loop with `num_bins` = 1 and `z_flip` = false.

- **Per voxel:**
  - dBI3D = 10 log10(max(|J1|² + |J2|² (+ 2·1e-30), eps32)).
  - R3D = atan(|J1|, max(|J2|, eps32)) in degrees, computed in Float32.
- **Surface:** `find_surface_plane_guided` (`SurfacePlaneGuided.cpp`), then
  surf = clamp(round(Int, ·), 1, nz). The finder works in five steps:
  1. Noise-floor correction, then a σ = 2 Gaussian (9 taps per axis, replicate border).
  2. Floor rule: thr 4 dB, sustain 10, zmin 30. Detections with fewer than 3000 connected
     A-lines (4-connectivity) are dropped, then a 7×7 median that ignores NaN.
  3. Tissue test: 20 px below the surface, more than 6 dB above the floor. Fewer than 500 tissue
     A-lines means no maps; such tiles are listed in `no_tissue.txt`.
  4. Robust plane: RANSAC, then Tukey IRLS.
  5. Floor rule repeated within ±10 px of the plane, falling back to the plane where nothing is
     found, then a 5×5 median.

  `--surface-map` gives the surface instead, e.g. Julia's `tiles/<view>`.
- **AIP / MIP / ret:** z = surf..min(nz, surf+30), accumulated in Float32 in depth order. AIP
  divides by the window length, ret by the number of non-NaN voxels.
- **Legacy orientation** (`compute_enface_ori_legacy_window`):
  - window z1 = min(nz, max(1, surf+5)) .. min(nz, z1+30);
  - sum of c/|c|·cis(−2·κ·z) over the window, where c = J1·conj(J2) in ComplexF64, κ = 0.341°/px
    and z is the absolute depth index;
  - result θ = angle/2 in degrees.
- **Legacy birefringence** (`fitBirefringenceLegacy`, the live definition at
  `TissueMetrics.jl:1837`), over the same window, in Float32:
  - the window is truncated at the first 0;
  - OPD = R/360·1.3 against depth 6.02·k;
  - sliding least-squares fits;
  - result |slope|, 90th percentile.
- **Output:** `spectral_####_{surf,aip,mip,ret}_.nii` and
  `spectral_####_legacy_{biref,ori}_181um_off5_.nii`, the same names as Julia's. Maps are
  `[A-line, B-scan]`, like Julia's and the app's.

`--complex DIR|PATTERN` skips spectral2complex and loads a Julia complex volume instead
(`<tile>_complex.nii` from `julia_reference_tile.jl`). That compares only the post-FFT
processing.

## Checks done (tile 137, 2026-11-23)

The Julia maps come from `julia_reference_tile.jl` (Julia 1.12, the Linc repo's Manifest).

- **Legacy vs the app's saved maps:** AIP, MIP, retardance, orientation and surface are 100 %
  identical.
- **Post-FFT processing:** C++ `--complex` on Julia's own complex volume (jitter-aligned)
  against Julia's maps.
  - The plane is z = 226.63 − 0.0074 x − 0.0450 y, with 118 355 tissue A-lines and 263
    fallbacks, the same as Julia's.
  - 4 of 122 500 surface pixels differ by 1 px. They are floor-rule threshold ties from Gaussian
    rounding: Julia uses a dense 9×9×9 kernel, the port three 1D passes.
  - Away from those 4 A-lines, the rest is bit-identical or within 1 ulp:

    | Map | Bit-identical pixels |
    |---|---|
    | AIP, MIP | 99.9 % |
    | Retardance | 93.7 % |
    | Orientation | 100 % |
    | Birefringence | 86.6 % |

  - Every pixel is within the tolerances (0.1 dB, 0.5°, 2°).
- **Raw spectra → maps:** C++ `--pipeline julia` against Julia with `jitter_align = false`.
  - The surface is 100 % identical.
  - The largest differences are float rounding:

    | Map | Max difference |
    |---|---|
    | AIP | 3.8e-5 dB |
    | MIP | 1.5e-5 dB |
    | Retardance | 3.8e-5° |
    | Orientation | 0.005° |
    | Birefringence | 3.5e-9 |

  - Without jitter alignment both find only a degenerate plane at z = 30 (888 tissue A-lines) on
    this tile. With it, Julia finds the tissue at z ≈ 227, so `align_jitter` matters for the
    surface whenever raw spectra are the input.

## Known deviations

1. **`align_jitter` is not ported.** With raw spectra as input, the C++ path matches Julia run
   with `jitter_align = false`. The surface finder's noise floor was measured on jitter-aligned
   data, so on some tiles the floor rule behaves differently without jitter alignment.
2. **RANSAC random stream.** RANSAC draws its 3-point samples from `std::mt19937`, not Julia's
   `MersenneTwister(1)`. The Tukey IRLS refinement after it normally reaches the same plane.
3. **Float32 rounding.** Julia's `sum` (SIMD pairwise), `log10` and `atan` can differ from MSVC's
   by about 1 ulp.

## Run

```bat
set D=F:\sub-misctissue\2026_10_22_Human_tissue_2
set J=%D%\recording_session_20261102T174246444Z.json
rem Regression check: should equal the app's saved maps
build_and_run.bat --data %D% --json %J% --tiles 137 --out D:\temp\julia_equivalency\legacy
python compare_maps.py D:\temp\julia_equivalency\legacy %D% --tiles 137 --modalities aip,mip,retardance,orientation,surface_finding

rem Julia reference for one tile (jitter and nojitter subfolders)
julia +1.12 -t 8 julia_reference_tile.jl %D%\spectral_0137.nii D:\temp\julia_equivalency\julia_ref

rem Post-FFT processing only: C++ on Julia's complex volume vs Julia's maps
build_and_run.bat --data %D% --json %J% --tiles 137 --pipeline julia ^
    --complex D:\temp\julia_equivalency\julia_ref\jitter --out D:\temp\julia_equivalency\julia_from_complex
python compare_maps.py D:\temp\julia_equivalency\julia_from_complex D:\temp\julia_equivalency\julia_ref\jitter --tiles 137 --names julia --tolerance

rem Whole pipeline from raw spectra vs Julia without jitter alignment
build_and_run.bat --data %D% --json %J% --tiles 137 --pipeline julia --out D:\temp\julia_equivalency\julia
python compare_maps.py D:\temp\julia_equivalency\julia D:\temp\julia_equivalency\julia_ref\nojitter --tiles 137 --names julia --tolerance
```
