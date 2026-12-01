#=
julia_reference_tile.jl - Julia reference maps for one recorded tile, made exactly as step 1 of
PSOCTRec-linc-human-system/bin/run_linc_human_system_legacy.jl (spectral2complex + extract_psoct_metrics
with system_type = "LincHumanSystem"), to compare with julia_equivalency_test --pipeline julia.

    julia +1.12 -t 8 julia_reference_tile.jl <spectral_####.nii> <out_dir> [<linc repo>]

Writes, for <tile> = spectral_####:
    <out_dir>/jitter/<tile>_{surf,aip,mip,ret}_.nii, <tile>_legacy_{biref,ori}_181um_off5_.nii
                                      the Linc pipeline as it is (jitter_align = true)
    <out_dir>/jitter/<tile>_complex.nii   its complex volume (J1 re, J1 im, J2 re, J2 im along dim1)
    <out_dir>/nojitter/...                the same with jitter_align = false (the C++ port has no
                                          align_jitter), maps and complex volume
=#
const RAW = abspath(ARGS[1])
const OUT = abspath(ARGS[2])
const LINC = length(ARGS) >= 3 ? ARGS[3] :
    raw"C:\Users\Ayman\Documents\PSOCT_Julia\PSOCTRec-linc-human-system\PSOCTRec-linc-human-system"

import Pkg
Pkg.activate(LINC; io = devnull)
using PSOCTRec, NIfTI
using PSOCTRec.Interferometry: spectral2complex, SpectralOpts, OutputOpts

const SYSTEM = "LincHumanSystem"
tile = replace(basename(RAW), r"\.nii(\.gz)?$" => "")
for (name, jitter) in (("jitter", true), ("nojitter", false))
    dir = joinpath(OUT, name)
    mkpath(dir)
    t0 = time()
    vol = only(values(spectral2complex(RAW, SpectralOpts(), OutputOpts(); system_type = SYSTEM, use_gpu = false,
                                       jitter_align = jitter)))
    niwrite(joinpath(dir, "$(tile)_complex.nii"), NIVolume(vol))
    try
        extract_psoct_metrics("", "", 30, 6.02f0, dir, ["legacy"], false, 1.3f0;
                              V_in = vol, base_name_override = tile, system_type = SYSTEM, use_gpu = false)
    catch err
        occursin("tissue A-lines (< 500)", sprint(showerror, err)) || rethrow()
        open(io -> println(io, tile), joinpath(dir, "no_tissue.txt"), "a")
        println("$name: no tissue (surface finder), no maps")
    end
    println("$name: done in $(round(time() - t0, digits = 1)) s, size $(size(vol))")
end
