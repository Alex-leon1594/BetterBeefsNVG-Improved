# Documentación técnica

Para quien quiera modificar el mod. Rutas relativas a `gamedata/`.

## Scripts

| Archivo | Función |
|---|---|
| `scripts/z_beefs_nvgs.script` | Núcleo: encendido, brillo, batería, sonido y envío de parámetros a los shaders |
| `scripts/z_beefs_nvgs_ir.script` | Infrarrojo y térmica: teclas, consumo y estado |
| `scripts/z_beefs_nvgs_lens.script` | Lluvia, vaho, desgaste y mantenimiento |
| `scripts/z_beefs_nvgs_hud.script` | Indicadores en pantalla |
| `scripts/z_beefs_nvgs_ui.script` | Menú dentro del juego |
| `scripts/z_beefs_nvgs_mcm.script` | Opciones y valores de serie |

La interfaz tiene tres variantes (`ui_*.xml`, `_16.xml` y `_21.xml`); el motor elige según la proporción de la pantalla. Los textos rusos y ucranianos van en **windows-1251**.

## Parámetros de los shaders

El script los empaqueta en `pack_nvg_data()` y `pack_nvg_data_2()`, y los envía con `shader_param_7` y `shader_param_8`. Cada componente debe quedar entre −100 y 100. Solo se reenvían si cambian.

**`shader_param_8`**

| | Parte entera | Decimales |
|---|---|---|
| x | generación (1–3) | número de tubos |
| y | ganancia × 10 | umbral de quemado |
| z | viñeta × 100 | interferencias |
| w | ajuste del mundo × 10 | fondo alrededor de los tubos |

**`shader_param_7`**

| | Parte entera | Decimales |
|---|---|---|
| x | animación de bajar las gafas | bloom (1 dígito) + desgaste (2) |
| y | color, parte alta | radio del tubo (1) + vaho (2) |
| z | color, parte baja | alcance del desenfoque (1) + gotas (2) |
| w | color del bloom × 10 + desenfoque | `cerca × 275 + IR × 25 + térmica` (4 dígitos) |

En `w`: `cerca` va de 0 a 20, `IR` de 0 a 10 y `térmica` de 0 a 24. La térmica es `estilo × 4 + color + 1`, más 12 si se marca el fuego; 0 es apagada.

## Destinos de render

| Pasada | Destinos |
|---|---|
| G-buffer | 0 posición y normal · 1 albedo · **2 calor** · 3 vectores de movimiento |
| Forward (partículas) | 0 color · **1 calor** · 2 vectores de movimiento |

El calor se lee en la visión nocturna como `s_heat`: **R** = cuerpos (lo escribe el motor), **G** = fuego (lo escriben los shaders de partículas de este mod).

`bnvg_fire.h` no escribe calor si la térmica está apagada.

## Cómo funciona cada efecto

Todo está en `shaders/r3/night_vision.h`, con el prefijo `bnvg_`.

**Infrarrojo.** `bnvg_ir_light()` calcula el haz, la caída con la distancia y el ángulo de la superficie. La luz se suma solo en el margen que queda hasta el punto de quemado, y compensa en parte la ganancia. Sin eso, con el brillo al máximo se quemaba casi toda la imagen.

**Térmica.** `bnvg_thermal_mask()` devuelve contorno, cuerpo, temperatura y fuego. La temperatura depende de cuánto mira la superficie hacia el ojo, usando la línea de visión real de cada píxel (`bnvg_ray()`), no el eje de la cámara.

**Manos propias.** Los `deffer_base_hud_*.ps` escriben calor 0. Además hay un seguro por distancia, entre 0,35 y 0,55 m.

**Cadáveres y zombis.** Los gestiona el motor con `heat_vision_cooldown`, `heat_vision_cooldown_time` (ms) y `heat_vision_zombie_cold`.

## Cuidado con

- `night_vision.h` lo incluyen también shaders de otros mods (`fakescope.ps`, y `combine_1.ps` y `sky2.ps` de Atmospherics o Beef's NVG). Añade funciones con prefijo `bnvg_`; no cambies las que ya existen.
- En `s_blur_2`, el canal azul es **profundidad**, no imagen.
- En la imagen de la visión nocturna, el azul guarda el albedo de las superficies. De noche es muy bajo (en torno a 0,025).
- LuaJIT admite como máximo 60 *upvalues* por función.
- Un DDS con la cabecera mal formada (no son 128 bytes) cierra el juego.

## Archivos copiados de otros mods

Si el mod de origen se actualiza, hay que volver a copiarlos y aplicar el cambio:

| Archivo | Origen | Cambio |
|---|---|---|
| `deffer_base_hud_bump.ps`, `_flat`, `_aref_bump`, `_aref_flat` | Screen Space Shaders 23 | `O.H = float4(0, 0, 0, 0);` después de `O.velocity = …` |
| `cfrw_flame.ps` | Campfire Visual Rework v1.9 | Salida de calor con `bnvg_fire.h` |
