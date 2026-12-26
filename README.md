# STOMIX Alpha

Pedalera virtual multi-efecto para producción musical. Plugin **VST3** (Audio Effect, estéreo) hecho con **JUCE 8** y C++17, pensado para Windows 10/11 x64 y FL Studio.

Esta es la **versión Alpha**: base técnica para versiones futuras. Cuatro pedales independientes, cada uno con DSP real:

| Pedal | Controles | Procesado |
|---|---|---|
| 01 · OVERDRIVE | DRIVE, TONE, LEVEL | Saturación asimétrica suave (tanh), filtro tonal, bloqueo de DC y limitador de salida |
| 02 · CHORUS | RATE, DEPTH, MIX | Dos líneas de retardo moduladas por LFO, desfase estéreo de 90° |
| 03 · DELAY | TIME (1–2000 ms), FEEDBACK, MIX | Delay estéreo con lectura interpolada; feedback limitado a 0.9 y saturado |
| 04 · REVERB | SIZE, DECAY, DAMPING, MIX | Freeverb (`juce::Reverb`) |

Cada pedal tiene **ON/OFF**, se **selecciona** haciendo clic en él y el **orden de la cadena** se cambia con los botones `<` `>`. El **Master** controla el nivel general. Los presets se pueden **guardar y cargar** como archivos `.stomix` (XML), y hay tres presets de fábrica.

## Estructura

```
CMakeLists.txt                     Proyecto CMake; descarga JUCE 8.0.4 con FetchContent
Source/
  Parameters.h                     IDs y rangos de parámetros, orden de la cadena
  PluginProcessor.{h,cpp}          Procesado, cadena, estado, presets
  PluginEditor.{h,cpp}             Interfaz principal
  Presets.{h,cpp}                  Presets de fábrica
  ui/PedalPanel.h                  Componente de cada pedal
  dsp/Overdrive.h  dsp/Chorus.h  dsp/Delay.h  dsp/Reverb.h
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

- Cada `push` a `main` y cada Pull Request compila el VST3 en `windows-2022`, ejecuta el test de ida y vuelta de estado (`STOMIX_StateTest`) y sube el bundle como artifact de GitHub Actions llamado `STOMIX-Alpha-windows-x64`.
- Un tag `vX.Y.Z` además publica una **Release** (pre-release) con `STOMIX-Alpha-windows-x64.zip`.

### Convención de entrega (no cambiar)

- Los artifacts contienen **solo el bundle `STOMIX Alpha.vst3`**, sin zip dentro. Al descargar el artifact de GitHub ya obtienes el zip de Actions y dentro está el plugin, sin carpetas duplicadas.
- El zip de la Release contiene **un único nivel**: `STOMIX Alpha.vst3/`. Se descomprime directamente en `C:\Program Files\Common Files\VST3\`.

## Notas de la Alpha

- Sincronización a BPM: no implementada (no es obligatoria en esta versión).
- Oversampling: no implementado en la saturación del overdrive; puede aparecer aliasing en agudos con DRIVE alto. Candidato para la siguiente versión.
- Reverb: Freeverb no tiene controles de size y decay separados, así que SIZE y DECAY se combinan en su tamaño de sala (DECAY pesa más).
- Los pedales desactivados no se procesan; al activarlos no hay fundido, por lo que puede oírse un pequeño salto.
- Solo se admiten buses estéreo.
