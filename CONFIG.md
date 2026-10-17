# xc2fsr settings (config.ini)

`sd:/atmosphere/contents/0100E95004038000/xc2fsr/config.ini` is read once when the game starts. Unknown keys are ignored,
a missing key keeps its default. Most settings can also be changed in game: hold **ZL** and press **Down** to open the
xc2fsr menu (D-pad to move and change, **A** to open a page or run an item, **B** back, "Close menu" closes it). "Save to config.ini" in the menu writes
the current values back to this file.

Settings marked **(restart)** are only read when the game starts.

xc2fsr only works on the unmodified XC2 3.0.1 game code. At start it checks every piece of game code it would change:
- **FPSLocker's XC2 patch applied** (SaltyNX `FPSLocker/patches/0100E95004038000/4F5C96E2D97F45AC.bin`): xc2fsr
  does nothing except its title screen label, shown in a **red** box instead of the black one. Delete or disable that
  patch to use xc2fsr.
- **Any other change** to that code (another game version, another code patch): xc2fsr does nothing at all (no label).

In-game menu: **Mode** (`mode`), **FSR settings** (`frame_generation`, `fg_mode`, `fg_multiplier`, `fsr_sharpening`,
`fsr_sharpness`, `bloom_source`, `shading_change`, `thin_feature_locks`, `history_bilinear`, `luma_instability`,
`game_sharpness`), **Game settings** (Dynamic resolution page: `dynres*` heights; `motion_blur`, `anisotropic_filtering`), **Mod settings**
(`output_1080p`, `vsync_interval`, `stats_overlay`). The other keys are config.ini only. Next to
the restart items the menu shows the value currently in use. While frame generation runs, "FG: disable temporarily" turns it
off at once (not saved; off again at every start).

## Boot settings

| Setting | Default | What it does |
|---|---|---|
| `output_1080p` **(restart)** | `1` | `1` = 1920x1080 output when docked (FSR upscales the 3D image to it). `0` = the game's 1280x720. In handheld the game keeps rendering for the 1280x720 screen. |
| `frame_generation` **(restart)** | `0` | `1` = FSR 3.1 frame generation is available (about 65 MB, 110 MB with `output_1080p`, more with `fg_multiplier` 3 / 4: about 160 MB at 4x with `output_1080p`; taken at start). It then runs as `fg_mode` says. Needs `mode = 3`. |

## FSR

| Setting | Default | What it does |
|---|---|---|
| `mode` | `3` | Anti-aliasing: `0` = none, `1` = the game's TMAA without its sharpening, `2` = the game's TMAA with its sharpening (the unmodified game), `3` = FSR 3.1 upscaler. |
| `fsr_sharpening` | `2` | FSR's own sharpening (RCAS) after upscaling: `0` = off, `1` = fixed (strength `fsr_sharpness`), `2` = adaptive: extra strong (-0.25), but held back on thin horizontal line structures such as reflections on water, which fixed sharpening turns into stripes. |
| `fsr_sharpness` | `-0.25` | Strength of the fixed sharpening (`fsr_sharpening = 1` only): `-0.25` = extra strong, `0` = AMD's strongest, up to `0.5` = weaker. |
| `game_sharpness` | `0` | Mode 3: multiplier for the game's own sharpening that runs after FSR (`1` = unchanged, `0` = off). |
| `shading_change` | `2` | Detects lighting / texture animation changes so FSR drops stale history there. `0` = off (about 0.5 ms faster, may ghost a little on moving shadows or flickering light), `1` = on, `2` = fast version. |
| `thin_feature_locks` | `1` | `1` = keep more detail on thin lines (costs some GPU time). |
| `history_bilinear` | `1` | `1` = cheaper history sampling (slightly softer in motion), `0` = sharper 5-tap filter. |
| `luma_instability` | `1` | FSR's flicker reduction (menu: "Stabilize luma"). `0` = off: faster, a little more flicker. |
| `bloom_source` | `2` | Bloom in mode 3 (FSR replaces the game's TMAA pass, which also made the bloom): `2` = fast (close to the game's, about 0.8 ms), `1` = original (the game's exact bloom, about 1.35 ms), `0` = no bloom. |

## Dynamic resolution

The game lowers the 3D resolution under GPU load, in 6 steps between a minimum and a maximum height. Gameplay and
cutscenes have their own switch and ranges. Heights are in lines of a 16:9 image; the game makes whole percents of its
display size, rounded up to 8 pixels (540 becomes 544).

| Setting | Default | What it does |
|---|---|---|
| `dynres` | `1` | `1` = dynamic resolution in gameplay, `0` = fixed 720p (728 docked with `output_1080p`). |
| `dynres_cutscenes` | `1` | The same for cutscenes. |
| `dynres_docked_min`, `dynres_docked_max` | `504`, `720` | Gameplay height range when docked (the game's own: 504-720). |
| `dynres_handheld_min`, `dynres_handheld_max` | `378`, `540` | Gameplay height range in handheld (the game's own: 378-540). |
| `dynres_cut_docked_min`, `dynres_cut_docked_max` | `504`, `720` | Cutscene height range when docked. |
| `dynres_cut_handheld_min`, `dynres_cut_handheld_max` | `378`, `540` | Cutscene height range in handheld. |
| `dynres_margin` | `20` | Safety margin (1-20 %) of dynamic resolution in gameplay: it keeps the GPU load at least this much under the frame time of the frame rate `vsync_interval` gives. When it falls under target + margin the resolution drops at once (to about target + 2 x margin); it rises (several 16-pixel steps at once if there is room) when the frame rate is predicted to stay about 1.6 x margin above the target. Larger = steadier, lower resolution. With frame generation the game's GPU load is used instead. |
| `dynres_cut_margin` | `10` | The same for cutscenes, where the frame rate is fixed at 30: the GPU load must stay this much under the 30 FPS frame time. |

## Frame rate

By default the game runs at 30 FPS (`vsync_interval = 2`). With `vsync_interval = 1` it runs up to 120 FPS, never faster than the display refreshes (60 Hz on the
Switch's screen and most TVs), with the game speed following the real frame time. Cutscenes always run at 30 FPS.

Triple buffering is always on: xc2fsr gives the game's double-buffered window a third image and shows the frames at
the display's refresh (vsync). If the window already has three images (for example SaltyNX's triple buffer), it is left
as it is.

| Setting | Default | What it does |
|---|---|---|
| `vsync_interval` | `2` | Display refreshes per game frame outside cutscenes: `1` = every refresh (60 FPS at 60 Hz, up to 120 on 120 Hz displays), `2` = 30 FPS at 60 Hz, `3` = 20 FPS, `4` = 15 FPS. The refresh rate is measured, so other rates work too (40-120 Hz, e.g. 50 Hz set with FPSLocker: `1` = 50 FPS, `2` = 25). Dynamic resolution aims for this frame rate. If another tool (e.g. FPSLocker) sets a different interval, the mod follows that one and the statistics overlay shows `vsync N forced`. |

## Frame generation

Only with `frame_generation = 1`. AMD's optical flow and frame interpolation create frames between the real ones from
the 3D image (without the UI), FSR's depth and motion vectors; the UI is laid over the generated frames.

| Setting | Default | What it does |
|---|---|---|
| `fg_mode` | `1` | `0` = every frame (the game runs at 30 FPS, 60 shown), `1` = cutscenes only (the rest of the game runs unlocked without it), `2` = never. The menu offers 0 and 1. |
| `fg_multiplier` **(restart)** | `2` | Images per real frame: `2` = one generated frame between two real ones (30 shown as 60), `3` for 90 Hz displays, `4` for 120 Hz displays. 3 and 4 on a 60 Hz display give uneven motion. Each step above 2 needs a little more memory (and `4` a 4th window buffer). Changing it (up or down) needs a restart: the menu saves it, the game keeps the old value until then. |

## Other

| Setting | Default | What it does |
|---|---|---|
| `motion_blur` | `1` | `0` = the game's motion blur is not drawn. |
| `anisotropic_filtering` | `0` | Anisotropic texture filtering: `0` = what the game asks for (1x, no anisotropic filtering, on the textures checked), `1` = 2x, `2` = 4x, `3` = 8x, `4` = 16x, forced on every mipmapped texture the game filters linearly. Sharper ground and walls at grazing angles; costs some GPU time. Takes effect after a restart. |
| `stats_overlay` | `0` | `1` = statistics in the top right corner: fps, FSR / frame generation GPU time, generated frames, render size, docked / handheld, frame rate. |
