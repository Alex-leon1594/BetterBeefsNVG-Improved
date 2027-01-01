# Technical documentation

For anyone who wants to modify the mod. Paths are relative to `gamedata/`.

## Scripts

| File | Purpose |
|---|---|
| `scripts/z_beefs_nvgs.script` | Core: power, brightness, battery, sound, and sending parameters to the shaders |
| `scripts/z_beefs_nvgs_ir.script` | Infrared and thermal: keys, battery use and state. Also reads the focus key |
| `scripts/z_beefs_nvgs_lens.script` | Rain, fogging, wear and servicing |
| `scripts/z_beefs_nvgs_hud.script` | On-screen indicators |
| `scripts/z_beefs_nvgs_ui.script` | In-game menu |
| `scripts/z_beefs_nvgs_mcm.script` | Options and defaults |

The UI comes in three variants (`ui_*.xml`, `_16.xml` and `_21.xml`), and the engine picks one by aspect ratio. Russian and Ukrainian text files use **windows-1251** encoding.

## Shader parameters

`pack_nvg_data()` and `pack_nvg_data_2()` pack them, and they are sent through `shader_param_8` and `shader_param_7`. Each component must stay between −100 and 100. They are only sent again when they change.

**`shader_param_8`**

| | Integer part | Decimals |
|---|---|---|
| x | generation (1–3) | number of tubes |
| y | gain × 10 | whiteout threshold |
| z | vignette × 100 | glitch strength |
| w | world offset × 10 | background around the tubes |

**`shader_param_7`**

| | Integer part | Decimals |
|---|---|---|
| x | flip-down animation | bloom (1 digit) + wear (2) |
| y | color, high part | tube radius (1) + fogging (2) |
| z | color, low part | near blur range (1) + raindrops (2) |
| w | bloom saturation × 10 + image blur | `focus × 275 + IR × 25 + thermal` (4 digits) |

In `w`, `focus` goes from 0 to 35: 0–20 is focused far (blur of what is near), and 21–35 is focused near (blur of what is far). `IR` goes from 0 to 10, and `thermal` from 0 to 24. The thermal value is `style × 4 + color + 1`, plus 12 if fire is shown. 0 means off.

## Render targets

| Pass | Targets |
|---|---|
| G-buffer | 0 position and normal · 1 albedo · **2 heat** · 3 motion vectors |
| Forward (particles) | 0 color · **1 heat** · 2 motion vectors |

The night vision shader reads heat from `s_heat`. **R** holds bodies, with heat values provided by the engine. **G** holds fire, written by the particle shaders in this mod.

`bnvg_fire.h` writes no heat while thermal is off.

## How each effect works

Everything is in `shaders/r3/night_vision.h`, with the `bnvg_` prefix.

**Infrared.** `bnvg_ir_light()` computes the beam, the distance falloff and the surface angle. The light only fills the headroom left below the whiteout threshold, and partly compensates for gain. Without this, maximum brightness blew out most of the image.

**Thermal.** `bnvg_thermal_mask()` returns outline, body, temperature and fire. Temperature depends on how much the surface faces the eye, using the true line of sight of each pixel (`bnvg_ray()`) instead of the camera axis.

**Focus.** `bnvg_defocus()` gives the blur of a depth, and `bnvg_focus_gather()` blurs with 24 samples weighted by it. It starts from `s_image` and not from `s_blur_2` alone, which already carries the vignette. To fade another effect with the blur, use `bnvg_defocus()`: the mix returned by the gather jumps to 1 as soon as the blur starts, and would draw a line on the ground.

**3D scopes.** 3DSS draws a magnified image that the G-buffer does not match. `bnvg_in_scope_lens()` finds the lens, and thermal, near blur and the infrared beam are skipped there. It always returns false unless `BNVG_SCOPE_LENS` is defined before including `night_vision.h`, as the three `nightvision_gen_*.ps` do. `fakescope.ps` declares the same constants, so it must not define it.

**Own hands.** The `deffer_base_hud_*.ps` shaders write zero heat. There is also a distance safeguard between 0.35 and 0.55 m.

**Corpses and zombies.** `bnvg_uneven_cooling()` reshapes the single heat value that the engine gives for each body. The engine handles the rest through `heat_vision_cooldown`, `heat_vision_cooldown_time` (ms) and `heat_vision_zombie_cold`.

## Watch out for

- `night_vision.h` is also included by shaders from other mods (`fakescope.ps`, plus `combine_1.ps` and `sky2.ps` from Atmospherics or Beef's NVG). Add new functions with the `bnvg_` prefix, and do not change existing ones.
- `particle.ps` is also included by 3DSS and NextRay Engine shaders that rename `main` and expect only a color. Keep its `#ifdef main` branch.
- In `s_blur_2`, the blue channel is **depth**, not image.
- In the night vision image, blue stores surface albedo. At night it is very low (around 0.025).
- LuaJIT allows at most 60 upvalues per function.
- A DDS file with a malformed header (it must be 128 bytes) crashes the game.

## Files copied from other mods

If the source mod is updated, copy the files again and reapply the change:

| File | Source | Change |
|---|---|---|
| `deffer_base_hud_bump.ps`, `_flat`, `_aref_bump`, `_aref_flat` | Screen Space Shaders 23 (same files in 24) | `O.H = float4(0.0, 0.0, 0.0, 0.0);` after `O.velocity = …` |
| `cfrw_flame.ps` | Campfire Visual Rework v1.9 | Heat output through `bnvg_fire.h` |
