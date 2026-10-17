# xc2fsr shader sources

The GLSL sources of every shader in `shaders.pak`, and the scripts that build them.

| Folder | Contents |
|---|---|
| `fidelityfx/gpu` | AMD FidelityFX SDK 1.1.4 shader headers (FSR 3.1 upscaler, optical flow, frame interpolation, SPD), ported to NVN and changed for xc2fsr. Every change is marked `xc2fsr:` or sits behind an `XC2FSR_*` define. `xc2fsr/` holds xc2fsr's own headers (group strips, Xenoblade TMAA outputs). |
| `fidelityfx/shaders/fsr3upscaler` | Entry files (`*_pass.glsl`) of the FSR 3.1 upscaler passes. |
| `fidelityfx/vk` | AMD's unmodified Vulkan entry files of the optical flow and frame interpolation passes (`build_fg.sh` adapts them while building). |
| `xc2fsr` | xc2fsr's own compute shaders: the TMAA bloom passes (`tmaa_bloom*.comp`), two debug shaders (`fsrprobe`, `mvdebug`) and the full-size UI over generated frames (`xc2fsr_ui_full.comp`, in `shaders/fg`). |
| `build` | Build scripts. `build_all.sh` builds everything. |

## Building

```
export GLSLC_EMU=<folder with compile_shader.py>
export GLSLC_ELF=<NVN shaderCompiler.elf>
shader_src/build/build_all.sh <out dir> [shaders]
```

- `glslangValidator`, `spirv-opt` and `spirv-val` (Vulkan SDK) turn GLSL into SPIR-V.
- NVN's shader compiler (glslc from the Nintendo SDK, not included) turns SPIR-V into the console's binaries. `nvn_pipeline.sh` runs it through a runner (`GLSLC_EMU`) that executes `GLSLC_ELF` and writes the `.bin` / reflection files.
- Result: `<out dir>/shaders/<name>.code.bin` + `.control.bin` and `shaders/fg/`, the layout of the repo's `shaders/` folder. With the optional second argument the results are compared with that folder.
- `tools/pack_shaders.py <shaders> <shaders.pak>` packs them; `dev/gen_manifests.py` writes the manifests the module checks them against.
- `JOBS` (default 2) = glslc runs at once. Some passes need several GB of memory each.

How each binary is built (defines per pass) is in `build/build_all.sh`. The `*_alt*` files in `shaders/` are debug A/B copies, not built by it.
