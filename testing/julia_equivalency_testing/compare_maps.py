"""Compare two sets of en-face maps tile by tile (C++ vs Julia, or legacy vs the app's own maps).

    python compare_maps.py A_DIR B_DIR --tiles 137,731
    python compare_maps.py D:/temp/julia_equivalency/julia D:/temp/julia_equivalency/julia_ref/jitter \
        --tiles 137 --names julia --tolerance

Each modality is found as A_DIR/<name> and B_DIR/<name>. The default names are the C++ ones:
    aip, mip, retardance, orientation, surface_finding   spectral_####_processed_<modality>.nii
    biref                                                spectral_####_legacy_biref_181um_off5_.nii
--names julia uses the extract_psoct_metrics names on both sides (spectral_####_{aip,mip,ret,surf}_.nii,
spectral_####_legacy_{biref,ori}_181um_off5_.nii).
--a-name / --b-name MODALITY=PATTERN override a name (PATTERN is a str.format string with {tile}).
--a-axes / --b-axes yx transposes a side's maps; Julia's maps are [A-line, B-scan] like the app's (xy).

Per modality it prints the share of identical pixels, max / mean / p99 |difference| and, with
--tolerance, the share within the expected tolerance from the task (AIP/MIP 0.1 dB, retardance
0.5 deg, orientation 2 deg). Orientation is compared as a circular difference wrapped into
[-90, 90). Pixels that are NaN in both maps count as equal; NaN in only one is reported.
Optional --mask-min-aip DB restricts the statistics to "tissue" pixels (A's AIP above DB).
"""
import argparse
import sys
from pathlib import Path

import nibabel as nib
import numpy as np

DEFAULT_NAMES = {
    "aip": "spectral_{tile:04d}_processed_aip.nii",
    "mip": "spectral_{tile:04d}_processed_mip.nii",
    "retardance": "spectral_{tile:04d}_processed_retardance.nii",
    "orientation": "spectral_{tile:04d}_processed_orientation.nii",
    "surface_finding": "spectral_{tile:04d}_processed_surface_finding.nii",
    "biref": "spectral_{tile:04d}_legacy_biref_181um_off5_.nii",
}
TOLERANCE = {"aip": 0.1, "mip": 0.1, "retardance": 0.5, "orientation": 2.0}

# extract_psoct_metrics names (Julia, and julia_equivalency_test --pipeline julia)
JULIA_NAMES = {
    "aip": "spectral_{tile:04d}_aip_.nii",
    "mip": "spectral_{tile:04d}_mip_.nii",
    "retardance": "spectral_{tile:04d}_ret_.nii",
    "orientation": "spectral_{tile:04d}_legacy_ori_181um_off5_.nii",
    "surface_finding": "spectral_{tile:04d}_surf_.nii",
    "biref": "spectral_{tile:04d}_legacy_biref_181um_off5_.nii",
}


def parse_names(items, base=DEFAULT_NAMES):
    names = dict(base)
    for item in items or []:
        key, _, pattern = item.partition("=")
        if key not in DEFAULT_NAMES or not pattern:
            sys.exit(f"bad name override {item!r}; use MODALITY=PATTERN, MODALITY one of {', '.join(DEFAULT_NAMES)}")
        names[key] = pattern
    return names


def load(path, axes):
    data = np.asarray(nib.load(str(path)).dataobj, dtype=np.float64).squeeze()
    return data.T if axes == "yx" else data


def tiles_from(spec):
    out = []
    for part in spec.split(","):
        a, _, b = part.partition("-")
        out.extend(range(int(a), int(b or a) + 1))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("a_dir")
    ap.add_argument("b_dir")
    ap.add_argument("--tiles", required=True)
    ap.add_argument("--modalities", default=",".join(DEFAULT_NAMES))
    ap.add_argument("--a-name", action="append")
    ap.add_argument("--b-name", action="append")
    ap.add_argument("--a-axes", choices=("xy", "yx"), default="xy")
    ap.add_argument("--b-axes", choices=("xy", "yx"), default="xy")
    ap.add_argument("--tolerance", action="store_true", help="also report the share within the task's tolerance")
    ap.add_argument("--mask-min-aip", type=float, help="only pixels whose A-side AIP exceeds this (dB)")
    ap.add_argument("--names", choices=("app", "julia"), default="app",
                    help="default file names on both sides: app (spectral_####_processed_<map>.nii) or "
                         "julia (spectral_####_{aip,mip,ret,surf}_.nii, _legacy_{biref,ori}_181um_off5_.nii)")
    opts = ap.parse_args()
    base = JULIA_NAMES if opts.names == "julia" else DEFAULT_NAMES
    a_names, b_names = parse_names(opts.a_name, base), parse_names(opts.b_name, base)

    for tile in tiles_from(opts.tiles):
        print(f"tile {tile}")
        mask = None
        if opts.mask_min_aip is not None:
            mask = load(Path(opts.a_dir) / a_names["aip"].format(tile=tile), opts.a_axes) > opts.mask_min_aip
            print(f"  tissue mask: {mask.mean() * 100:.1f}% of pixels (A AIP > {opts.mask_min_aip} dB)")
        for modality in opts.modalities.split(","):
            pa = Path(opts.a_dir) / a_names[modality].format(tile=tile)
            pb = Path(opts.b_dir) / b_names[modality].format(tile=tile)
            if not pa.is_file() or not pb.is_file():
                print(f"  {modality:16s} missing: {pa if not pa.is_file() else pb}")
                continue
            a, b = load(pa, opts.a_axes), load(pb, opts.b_axes)
            if a.shape != b.shape:
                print(f"  {modality:16s} shape {a.shape} vs {b.shape} (try --b-axes yx)")
                continue
            both_nan = np.isnan(a) & np.isnan(b)
            one_nan = np.isnan(a) ^ np.isnan(b)
            valid = ~np.isnan(a) & ~np.isnan(b)
            if mask is not None:
                valid &= mask
            diff = a - b
            if modality == "orientation":
                diff = (diff + 90.0) % 180.0 - 90.0  # circular, wrapped into [-90, 90)
            d = np.abs(diff[valid])
            if d.size == 0:
                print(f"  {modality:16s} no comparable pixels (NaN in both: {both_nan.sum()}, in one: {one_nan.sum()})")
                continue
            line = (f"  {modality:16s} identical {100 * np.mean(d == 0):6.2f}%  max|d| {d.max():.4g}  "
                    f"mean|d| {d.mean():.4g}  p99|d| {np.percentile(d, 99):.4g}")
            if opts.tolerance and modality in TOLERANCE:
                line += f"  within {TOLERANCE[modality]:g}: {100 * np.mean(d <= TOLERANCE[modality]):6.2f}%"
            if one_nan.any():
                line += f"  NaN in one only: {one_nan.sum()}"
            print(line)


if __name__ == "__main__":
    main()
