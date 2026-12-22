# Changelog

Changes made on top of BetterBeefsNVG.

## 2026-12-22

### Changed
- While the goggles are on, the infrared and thermal keys no longer trigger the game action bound to the same key (`X` toggles sprint in GAMMA).

### Fixed
- The image could stay on after the battery ran out a second time (with Anomaly's original event queue).
- A shader parameter went out of range when turning on with a low battery or during an emission.
- The turn-on animation ran faster at higher frame rates. It now always lasts as long as it did at 60 FPS.
- Turning off dazzle also turned off wear from your own shots.
- Explosions canceled by another mod still caused dazzle.
- The brightness level could be out of range after loading a save with fewer levels configured.
- The goggles stayed off after closing the PDA if "NVGs stay on when viewing PDA" was turned on while it was open.

## 2026-12-11

### Added
- Spanish translation of the in-game text and MCM options.
- Thermal also highlights fire.
- "Thermal camera" color, and a fill style with volume.
- Corpses cool down (60 s by default, adjustable).
- "Cold zombies" option (zombie mutants only).
- Thermal is visible in every GPNVG tube. It used to work only in the central ones.

### Fixed
- The infrared illuminator was barely visible.
- The infrared illuminator blew out the image at high brightness.
- Your own hands showed colored lines in thermal.
- People very close to you turned grey in thermal.
- Bodies near the sides of the screen looked purple, as if they were cold.
- Fire was shown in a single flat color.

## 2026-12-10

### Added
- Infrared illuminator and thermal fusion.
- Lens effects: raindrops, fogging, and wear with servicing.
- Battery and brightness indicators, and low battery effects.
- Dazzle from shots and explosions.
- Tube whine when turning on and off.
- Logarithmic brightness steps.

### Changed
- Redesigned in-game menu with four tabs.
- Smooth tube edges and gradual light washout.
