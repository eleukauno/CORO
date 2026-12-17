# CORO


**Novedad:** ventana escalable. Arrastrá la esquina de abajo a la derecha (60 % a 200 %); el tamaño se guarda con el proyecto.

Plugin de armonías para voz: arma un coro a partir de una sola toma, con hasta **8 capas** que podés prender, apagar, sumar o quitar, y una **reverb** integrada.

Formatos: VST3 (Windows / macOS), AU (macOS) y app Standalone.
Funciona en FL Studio, Ableton Live y cualquier DAW con VST3/AU.

## Cómo funciona

- **Modo Escala** (recomendado): elegís tonalidad y escala, y cada capa sigue la nota que cantás quedándose dentro de la escala. Una "3ra" se vuelve mayor o menor según la nota, como haría un coro de verdad.
- **Modo Cromático**: cada capa se corre un intervalo fijo en semitonos (+4, +7, -12...), sin importar la tonalidad.

Arriba a la derecha se ve la nota que detecta el plugin; si dice `--` no está encontrando una nota clara (respiraciones, ruido, consonantes).

## Controles

**Por capa (x8)**
| Control | Qué hace |
|---|---|
| CAPA n | Prende o apaga la capa |
| INTERVALO | Cuánto sube o baja la armonía (en semitonos; en modo Escala se muestra como 3ra, 5ta, 8va...) |
| AFIN. | Desafinación fina en cents, para engordar |
| PAN | Posición en el estéreo |
| Fader | Volumen de la capa |
| x2 | Duplica la capa con una copia desfasada abierta en estéreo |

**Abajo**: `TODAS ON`, `TODAS OFF`, `− CAPA` (apaga la última activa) y `+ CAPA` (prende la siguiente).

**Mezcla**: VOZ (tu voz original), CORO (todas las armonías), ANCHO (apertura estéreo), HUMANIZAR (pequeñas diferencias de tiempo y afinación entre capas), GLIDE (qué tan rápido siguen las armonías los cambios de nota), LOW CUT (filtro de graves solo para las armonías).

**MULTIVOZ** (botón para prenderlo): convierte cada capa en varias voces, como si fueran tomas grabadas en distintos momentos.
- VOCES X CAPA: de 2 a 5 voces por capa (con x2 suma una más, hasta 6).
- DESTIEMPO: cuánto se atrasa cada toma respecto de la otra (hasta 120 ms), con una pequeña deriva para que no suene a eco fijo.
- DISPERSIÓN: cuánto se abren en estéreo y se desafinan las copias entre sí.

**Reverb**: menú con tipos (Seco, Estudio, Cuarto, Sala, Plate brillante, Iglesia, Catedral, Espacio infinito) y perillas de TAMAÑO, BRILLO, ANCHO, PRE-DELAY, REV CORO (cuánta reverb lleva el coro), REV VOZ (cuánta lleva tu voz original) y SALIDA.

**Presets** (cada uno trae su propia reverb):
- CORO: Coro clásico, Coro de iglesia, Catedral (gregoriano), Coro angelical, Gospel, Terceras, Octavas
- URBANO: Dobles anchos, Stack R&B, Ad-libs trap, Fantasma, Drill oscuro
- MULTIVOZ: Tomas distintas (unísono), Multitud, Ejército grave
- MIS PRESETS: con GUARDAR guardás tu configuración. Quedan en `Documentos/CORO Presets` y aparecen en el menú.

## Tips

- Usalo sobre una voz **seca y en mono** (sin otros efectos antes), con el tune ya aplicado si usás Auto-Tune.
- Para tener solo el coro en un canal aparte, bajá VOZ al mínimo.
- Si el coro "tiembla", subí GLIDE; si llega tarde a los cambios de nota, bajalo.

## Compilar

Lo compila GitHub Actions solo en cada push (Windows y macOS): entrá a la pestaña **Actions**, abrí el último build y bajá `CORO-Windows` o `CORO-macOS`.

Para compilarlo a mano (necesitás CMake 3.22+ y Visual Studio 2022 o 2026 o Xcode):

```
cmake -B build
cmake --build build --config Release
```

Los archivos quedan en `build/Coro_artefacts/Release/`.

## Instalar

- **Windows**: copiá `CORO.vst3` a `C:\Program Files\Common Files\VST3\`
- **macOS**: `CORO.vst3` a `~/Library/Audio/Plug-Ins/VST3/` y `CORO.component` a `~/Library/Audio/Plug-Ins/Components/`

Después: en FL Studio, *Options → Manage plugins → Find plugins*; en Ableton, *Preferencias → Plug-ins → Re-escanear*.
