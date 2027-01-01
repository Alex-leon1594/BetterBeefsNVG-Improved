# Changelog

Changes made on top of BetterBeefsNVG.

## 2027-01-01 (v1.1.1)

### Added
- Focus key (`Alt + X` by default): switches the tubes between far and near focus.
- "Dimmed" option for the view around the tubes.
- Reflection of the image on the eyepiece ring.
- Corpses cool unevenly: arms, legs and head lose heat before the torso.
- Thermal outlines also mark limbs in front of the body.

### Changed
- Near blur gets wider the further something is from the focus, instead of fading in a fixed-size blur, and keeps clean edges around sharp objects.
- Film grain is finer, stronger in the dark and weaker where there is light.
- Inside the lens of a magnifying 3DSS scope, infrared light is even (off in thermal scopes), and thermal vision and near blur are not applied. They did not line up with the magnified image.

### Fixed
- Four shaders that include `particle.ps` did not compile with this mod enabled: `models_xanomaly_heat.ps` from 3DSS 5.06 and the three `bus_mask_particle*.ps` from NextRay Engine.
- Sharpening darkened the image where there was fogging or water on the lens.

## 2026-12-24 (v1.0.1)

### Fixed
- With FDDA Redone, the night vision key skipped the goggles animation if the `item_device.script` from Beef's NVG had priority over the one from FDDA.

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
