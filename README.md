# STOMIX Alpha

Pedalera virtual multi-efecto para producción musical. Plugin **VST3** (Audio Effect, estéreo) hecho con **JUCE 8** y C++17, pensado para Windows 10/11 x64 y FL Studio.

Versión **0.2.0** (Alpha): base técnica para versiones futuras. Cuatro pedales independientes, cada uno con DSP real:

| Pedal | Controles | Procesado |
|---|---|---|
| 01 · OVERDRIVE | DRIVE, TONE, LEVEL | Saturación asimétrica suave (tanh), filtro tonal, bloqueo de DC y limitador de salida |
| 02 · CHORUS | RATE, DEPTH, MIX | Dos líneas de retardo moduladas por LFO, desfase estéreo de 90° |
| 03 · DELAY | TIME (1–2000 ms), FEEDBACK, MIX | Delay estéreo con lectura interpolada; feedback limitado a 0.9 y saturado |
| 04 · REVERB | SIZE, DECAY, DAMPING, MIX | Freeverb (`juce::Reverb`) |

Cada pedal tiene **ON/OFF**, se **selecciona** haciendo clic en él y el **orden de la cadena** se cambia con los botones `<` `>`. El **Master** controla el nivel general. Los presets se pueden **guardar y cargar** como archivos `.stomix` (XML), y hay tres presets de fábrica.

## Escala 0–100%

Todos los controles de todos los pedales y el Master van de **0% a 100%**. Cada valor se convierte a unidades del DSP en `Source/Mapping.h`:

| Control | 0% | 100% | Curva |
|---|---|---|---|
| Overdrive DRIVE | 0 dB de pre-ganancia | 40 dB | potencia 1.5 |
| Overdrive TONE | 1.2 kHz | 12 kHz | logarítmica |
| Overdrive LEVEL / Master | silencio | +6 dB | potencia 2·p² |
| Chorus RATE | 0.05 Hz | 5 Hz | logarítmica |
| Chorus DEPTH | 0 ms | 3 ms de desfase | lineal |
| Delay TIME | 1 ms | 2000 ms | logarítmica |
| Delay FEEDBACK | 0 | 90% (tope de seguridad) | lineal |
| Reverb SIZE / DECAY / DAMPING / MIX | 0 | 1 | lineal |

Se puede escribir un valor a mano en cualquier control: `75` o `75%`.

**Compatibilidad:** los estados guardados con la versión 0.1 se convierten al cargarlos, así que suenan igual. Los IDs de parámetro no han cambiado, por lo que las automatizaciones siguen apuntando al mismo control, aunque ahora su escala es 0–100%.

## Estructura

```
CMakeLists.txt                     Proyecto CMake; descarga JUCE 8.0.4 con FetchContent
Source/
  Parameters.h                     IDs y rangos de parámetros, orden de la cadena
  PluginProcessor.{h,cpp}          Procesado, cadena, estado, presets
  PluginEditor.{h,cpp}             Interfaz principal
  Presets.{h,cpp}                  Presets de fábrica
  Mapping.h                        Conversión 0–100% -> unidades DSP
  dsp/Overdrive.h  dsp/Chorus.h  dsp/Delay.h  dsp/Reverb.h
  ui/PedalTheme.h                  Identidad de cada pedal (color, textura, LED)
  ui/Textures.h                    Texturas procedurales (generadas una vez, en mosaico)
  ui/StompLookAndFeel.h            Knobs con escala, fader, botones y combo
  ui/PedalComponents.h             Footswitch, LED y display LCD
  ui/PedalPanel.h                  Pedal completo: caja, tornillos, knobs, LCD, footswitch
.github/workflows/build-windows.yml  Compilación en Windows + artifact (+ Release en tags v*)
```

## Compilar en Windows

Requisitos: Visual Studio 2022 (carga de C++ para escritorio), CMake 3.22+ y Git.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target STOMIX_VST3
```

El bundle queda en `build/STOMIX_artefacts/Release/VST3/STOMIX Alpha.vst3`. Copia la carpeta `.vst3` a `C:\Program Files\Common Files\VST3\` y reescanea los plugins en FL Studio. Insértalo en un **Mixer Insert** (estéreo).

## CI / Releases

- Cada `push` a `main` y cada Pull Request compila el VST3 en `windows-2022`, ejecuta el test de ida y vuelta de estado (`STOMIX_StateTest`) y sube el bundle como artifact de GitHub Actions llamado `STOMIX-Windows-VST3`.
- Un tag `vX.Y.Z` además publica una **Release** (pre-release) con `STOMIX-Windows-VST3.zip`.

### Convención de entrega (no cambiar)

- Los artifacts contienen **solo el bundle `STOMIX Alpha.vst3`**, sin zip dentro. Al descargar el artifact de GitHub ya obtienes el zip de Actions y dentro está el plugin, sin carpetas duplicadas.
- El zip de la Release contiene **un único nivel**: `STOMIX Alpha.vst3/`. Se descomprime directamente en `C:\Program Files\Common Files\VST3\`.

## Notas de la Alpha

- Sincronización a BPM: no implementada (no es obligatoria en esta versión).
- Global Bypass: no implementado en esta versión.
- Oversampling: no implementado en la saturación del overdrive; puede aparecer aliasing en agudos con DRIVE alto. Candidato para la siguiente versión.
- Reverb: Freeverb no tiene controles de size y decay separados, así que SIZE y DECAY se combinan en su tamaño de sala (DECAY pesa más).
- Los pedales desactivados no se procesan; al activarlos no hay fundido, por lo que puede oírse un pequeño salto.
- Solo se admiten buses estéreo.
