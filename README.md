# CORO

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

**Reverb**: TAMAÑO, BRILLO, ANCHO, REV CORO (cuánta reverb lleva el coro), REV VOZ (cuánta lleva tu voz original) y SALIDA.

**Presets**: Coro clásico, Gospel, Terceras, Octavas, Dobles anchos, Fantasma.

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
