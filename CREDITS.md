# Credits and permissions

This mod adapts the work of other people. It is not an official release by any of them.

## Starting point

**BetterBeefsNVG**, an extended version of **Beef's NVG** by theRealBeef. This repository is a modified version of BetterBeefsNVG.

## Night vision effect

As listed in the header of `night_vision.h`, which is kept in this repository:

- **Beef (theRealBeef):** original shader design.
- **LVutner:** core architecture and mentorship.
- **Sky4Ace:** blur function basis.
- **Meltac:** advice and inspiration.
- **Mattias:** CRT effect (ShaderToy).
- **xwize:** luma sharpen (ShaderToy).
- **indiesunpraiser:** panoramic GPNVG-18, tonemap, bloom, halo, distance falloff and per-generation parameters.

The header allows distributing and adapting it with credit.

## Files taken from other mods

| Files | Source |
|---|---|
| `deffer_base_hud_{bump,flat,aref_bump,aref_flat}.ps` | Screen Space Shaders 23 by **Ascii1457** |
| `combine_2_naa.ps`, `pp_blur.ps`, `depth_of_field.ps` | Beef's NVG and Screen Space Shaders, adapted |
| `cfrw_flame.ps` | Campfire Visual Rework v1.9 by **Watso** |
| `particle.ps`, `particle_hard.ps` | Anomaly base shaders, adapted |

[Screen Space Shaders on ModDB](https://www.moddb.com/mods/stalker-anomaly/addons/screen-space-shaders)

The Screen Space Shaders and Campfire Visual Rework files are included because this mod needs to change a few lines in them. No explicit redistribution permission was found in either mod. If you are the author and want your files removed, please open an issue.

## License

This repository does **not** declare a license of its own. Each part remains under the terms of its original author.

S.T.A.L.K.E.R. is a trademark of GSC Game World.
