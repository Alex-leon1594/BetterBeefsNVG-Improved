# Créditos y permisos

Este mod adapta el trabajo de otras personas. No es un proyecto oficial de ninguna de ellas.

## Efecto de visión nocturna

Según la cabecera de `night_vision.h`, que se conserva en este repositorio:

- **Beef (theRealBeef):** diseño original del shader.
- **LVutner:** arquitectura principal y mentoría.
- **Sky4Ace:** base de la función de desenfoque.
- **Meltac:** consejos e inspiración.
- **Mattias:** efecto CRT (ShaderToy).
- **xwize:** realce de nitidez (ShaderToy).
- **indiesunpraiser:** GPNVG-18 panorámica, mapa de tonos, bloom, halo, caída con la distancia y parámetros por generación.

La cabecera permite distribuirlo y adaptarlo citando a sus autores.

## Archivos que proceden de otros mods

| Archivos | Origen |
|---|---|
| `deffer_base_hud_{bump,flat,aref_bump,aref_flat}.ps` | Screen Space Shaders 23, de **Ascii1457** |
| `combine_2_naa.ps`, `pp_blur.ps`, `depth_of_field.ps` | Beef's NVG y Screen Space Shaders, adaptados |
| `cfrw_flame.ps` | Campfire Visual Rework v1.9, de **Watso** |
| `particle.ps`, `particle_hard.ps` | Shaders base de Anomaly, adaptados |

[Screen Space Shaders en ModDB](https://www.moddb.com/mods/stalker-anomaly/addons/screen-space-shaders)

Los archivos de Screen Space Shaders y Campfire Visual Rework se incluyen porque el mod necesita cambiarles unas líneas. No he encontrado en ellos un permiso expreso de redistribución: si eres su autor y quieres que se retiren, abre una *issue*.

## Licencia

Este repositorio **no** declara una licencia propia: cada parte sigue las condiciones de su autor original.

S.T.A.L.K.E.R. es una marca de GSC Game World.
