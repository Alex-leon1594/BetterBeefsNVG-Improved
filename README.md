# BetterBeefsNVG Improved

Improved night vision for **S.T.A.L.K.E.R. Anomaly / GAMMA**. Built on *BetterBeefsNVG*, which is itself based on *Beef's NVG*. This version adds an infrared illuminator, thermal vision, a focus key, lens effects, battery effects and a redesigned in-game menu.

![Thermal vision with the "Thermal camera" color](docs/img/thermal.jpg)

## Features

**Image**
- Three goggle generations with 1, 2 or 4 tubes (Gen 3 is a GPNVG-18 style panoramic).
- Smooth tube edges, and gradual light washout tinted with the goggle color.
- Brightness levels spaced so that every step looks like the same change.
- Grain that behaves like a real tube: strong in the dark, weak where there is light.
- The eyepiece ring picks up the glow of the image, and the view around the tubes can be dimmed.

**Focus** (`Alt + X`)
- Switches the tubes between far and near focus. The further something is from the focus, the wider its blur.
- Focused near, your weapon and what is within arm's reach are sharp and the distance is blurred.

**Infrared illuminator** (`X`)
- Lights what is in front of you when there is no light to amplify.
- Fills in dark areas without blowing out bright ones, even at maximum brightness.

**Thermal Vision** (`Shift + X`, Gen 3 only by default)
- Highlights people, mutants and fire in every tube. It does not see through walls.
- Outline, fill or both, in orange, white, red or a thermal camera palette.
- Corpses cool down over time, arms and legs before the torso. Your own hands and weapon are not highlighted.

**Battery, lens and sound**
- Battery indicator, plus low battery effects. Infrared and thermal use extra battery.
- Raindrops, fogging when you are out of breath, and wear that you can service from the inventory.
- Dazzle from your own shots and from explosions that hit you. Tube whine when turning on and off.

| Infrared off / on | People and fire with thermal |
|---|---|
| ![Infrared comparison](docs/img/ir.jpg) | ![Thermal with a campfire](docs/img/fire.jpg) |

## Requirements

| Required | Why |
|---|---|
| Anomaly on **DirectX 11**, with *Modded Exes* compatible with the last update of Screen Space Shaders| Heat map and shader parameters |
| **Beef's NVG** (theRealBeef), enabled | This mod uses its `item_device.script`, its sound and several shaders |
| **Screen Space Shaders 23 or 24** (Ascii1457) | The shaders in this mod depend on it |
| **MCM** | Options and key bindings |

*Campfire Visual Rework v1.9* is optional. If you use it, its flames also give off heat.

Tested on GAMMA at 3440×1440 (21:9). Layouts for 16:9 and 4:3 are included, but have only been checked in a simulator, not in game.

In-game text is available in English, Spanish, Russian and Ukrainian. Spanish is used when the game language is set to `spa` (for example, by the GAMMA Spanish translation).

## Installation (Mod Organizer 2)

1. Close the game.
2. Download this repository as a ZIP and install it in MO2. The `gamedata` folder must be at the root of the mod.
3. Give it **higher priority** than Beef's NVG, Screen Space Shaders and Campfire Visual Rework.
4. If you have another version of BetterBeefsNVG, disable it.

The first load may take longer while the game recompiles the shaders.

## Controls

| Action | Default key |
|---|---|
| Turn the goggles on or off | **Hold** the night vision key (`N`) |
| Change brightness | **Tap** the night vision key |
| Infrared illuminator | `X` |
| Thermal | `Shift + X` |
| Focus far / near | `Alt + X` |
| Settings menu (with the goggles on) | `Shift + M` |

The infrared, thermal, focus and menu keys can be changed in MCM.

## Menu

![In-game menu (mockup)](docs/img/menu.jpg)

Four tabs: Image, View, IR / Thermal and Lens. `Tab` switches between them, and changes apply instantly. See [docs/OPTIONS.md](docs/OPTIONS.md) for every option.

## Known issues

- **"Cold zombies" only affects zombie mutants.** The engine does not apply it to zombified stalkers.
- **Updating Screen Space Shaders or Campfire Visual Rework** may break the files copied from them. See [docs/TECHNICAL.md](docs/TECHNICAL.md#files-copied-from-other-mods).
- **Atmospherics 2.69 (included in GAMMA):** five shaders of this mod replace its own with the Screen Space Shaders versions, so you lose its weapon materials and final image touches. To keep them, hide `combine_2_naa.ps` and the four `deffer_base_hud_*.ps` files of this mod in MO2. The shaders compile that way, but it has not been tested in game: your own hands may show up in thermal.
- **3D scopes:** thermal vision is not drawn inside the lens of a magnifying 3DSS scope, and infrared lights it evenly (it is off in thermal scopes).
- **3DSS thermal scopes:** your own hands and weapon give off no heat in them either.
- **HeatVision Overhaul:** not recommended alongside this mod on GAMMA. It conflicts with 3DSS and laser mods, and uses the same `N` key.
- **Performance** has not been measured.

## More information

- [Options](docs/OPTIONS.md)
- [Technical documentation](docs/TECHNICAL.md)
- [Changelog](CHANGELOG.md)
- [Credits and permissions](CREDITS.md)
