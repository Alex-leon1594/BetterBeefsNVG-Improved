# BetterBeefsNVG

Visión nocturna mejorada para **S.T.A.L.K.E.R. Anomaly / GAMMA**. Parte de *Beef's NVG* y añade un iluminador infrarrojo, fusión térmica, efectos de lente, gestión de batería y un menú dentro del juego.

![Fusión térmica con el color "Thermal camera"](docs/img/termica.jpg)

## Qué hace

**Imagen**
- Tres generaciones de gafas, con 1, 2 o 4 tubos (Gen 3 panorámica de tipo GPNVG-18).
- Bordes de los tubos suavizados y quemado progresivo de las luces, teñido del color de las gafas.
- Niveles de brillo repartidos para que cada paso se note igual.

**Infrarrojo** (`X`)
- Ilumina lo que tienes delante cuando no hay luz que amplificar.
- Rellena las zonas oscuras sin quemar las que ya están claras, aunque el brillo esté al máximo.

**Fusión térmica** (`Mayús + X`, de serie solo en Gen 3)
- Marca personas, mutantes y fuego en todos los tubos. No atraviesa paredes.
- Contorno, relleno o ambos; en naranja, blanco, rojo o con colores de cámara térmica.
- Los cadáveres se enfrían poco a poco. Tus manos y tu arma no se marcan.

**Batería, lente y sonido**
- Indicador de batería y efectos cuando queda poca. El infrarrojo y la térmica gastan más.
- Gotas de lluvia, vaho al quedarte sin aliento, y desgaste con mantenimiento desde el inventario.
- Deslumbramiento por tus disparos y por las explosiones. Zumbido del tubo al encender y apagar.

| Infrarrojo apagado / encendido | Personas y fuego con la térmica |
|---|---|
| ![Comparación del infrarrojo](docs/img/ir.jpg) | ![Térmica con hoguera](docs/img/fuego.jpg) |

## Requisitos

| Necesario | Para qué |
|---|---|
| Anomaly en **DirectX 11** con *Modded Exes* compatibles con Screen Space Shaders 23 | Mapa de calor y parámetros de los shaders |
| **Beef's NVG** (theRealBeef), activo | Este mod usa su `item_device.script`, su sonido y varios shaders |
| **Screen Space Shaders 23** (Ascii1457) | Los shaders de este mod usan los suyos |
| **MCM** | Opciones y teclas |

*Campfire Visual Rework v1.9* es opcional: si lo usas, sus llamas también dan calor.

Probado en GAMMA a 3440×1440. También trae la interfaz para 16:9 y 4:3, comprobada solo en simulación.

## Instalación (Mod Organizer 2)

1. Cierra el juego.
2. Descarga el repositorio como ZIP e instálalo en MO2 (la carpeta `gamedata` debe quedar en la raíz del mod).
3. Colócalo **con más prioridad** que Beef's NVG, Screen Space Shaders y Campfire Visual Rework.
4. Si tenías una versión anterior de BetterBeefsNVG, desactívala.

La primera carga puede tardar más: el juego recompila los shaders.

## Controles

| Acción | Tecla de serie |
|---|---|
| Encender o apagar las gafas | **Mantener** la tecla de visión nocturna (`N`) |
| Cambiar el brillo | **Pulsar** la tecla de visión nocturna |
| Infrarrojo | `X` |
| Térmica | `Mayús + X` |
| Menú (con las gafas puestas) | `Mayús + M` |

Las teclas de infrarrojo, térmica y menú se cambian en el MCM.

## Menú

![Menú dentro del juego (vista previa)](docs/img/menu.jpg)

Cuatro pestañas: imagen, vista, IR / térmica y lente. `Tab` cambia de pestaña y los cambios se ven al momento. Todas las opciones están en [docs/OPCIONES.md](docs/OPCIONES.md).

## Problemas conocidos

- **"Cold zombies" solo afecta a los zombis mutantes.** El motor no lo aplica a los stalkers zombificados.
- **Al actualizar Screen Space Shaders o Campfire Visual Rework** hay que rehacer los archivos copiados de ellos. Ver [docs/TECNICO.md](docs/TECNICO.md#archivos-copiados-de-otros-mods).
- **Miras térmicas de 3DSS:** tus manos y tu arma tampoco dan calor en ellas.
- **HeatVision Overhaul:** no recomendado junto a este mod en GAMMA; choca con 3DSS y los láseres, y usa la misma tecla `N`.
- **Rendimiento:** no está medido.

## Más información

- [Opciones](docs/OPCIONES.md)
- [Documentación técnica](docs/TECNICO.md)
- [Historial de cambios](CHANGELOG.md)
- [Créditos y permisos](CREDITOS.md)
