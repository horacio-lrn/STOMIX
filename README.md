# STOMIX Alpha

Pedalera virtual multi-efecto para producción musical. Plugin **VST3** (Audio Effect, estéreo) hecho con **JUCE 8** y C++17, pensado para Windows 10/11 x64 y FL Studio.

Versión **0.3.0** (Alpha, fase 2): doce pedales independientes, cada uno con DSP real. Cada pedal tiene **ON/OFF** con fundido de 30 ms, se **selecciona** haciendo clic en él y el **orden de la cadena** se cambia con los botones `<` `>`. La cadena se procesa en ese orden: cambiar la posición de dos pedales cambia el sonido. El **Master** controla el nivel general. Los presets se pueden **guardar y cargar** como archivos `.stomix` (XML).

## Pedales

| # | Pedal | Controles | Procesado |
|---|---|---|---|
| 01 | OVERDRIVE | DRIVE, TONE, LEVEL | Saturación asimétrica (tanh), filtro tonal, bloqueo de DC y limitador de salida |
| 02 | CHORUS | RATE, DEPTH, MIX | Dos líneas de retardo moduladas por LFO, desfase estéreo de 90° |
| 03 | DELAY | TIME (1–2000 ms), FEEDBACK, MIX | Delay estéreo con lectura interpolada; feedback limitado a 0.9 y saturado |
| 04 | REVERB | SIZE, DECAY, DAMPING, MIX | Freeverb (`juce::Reverb`) |
| 05 | DISTORTION | DRIVE, TONE, LEVEL | Paso alto de 120 Hz, clipping cúbico simétrico, lowpass tonal |
| 06 | FUZZ | FUZZ, TONE, VOLUME, BIAS | Ganancia alta con sesgo de DC antes de un clipper algebraico de dos etapas; DC blocker |
| 07 | COMPRESSOR | THRESH, RATIO, ATTACK, RELEASE, MAKEUP | Detector de pico estéreo enlazado, codo suave de 6 dB, ganancia de makeup |
| 08 | PHASER | RATE, DEPTH, FEEDBACK, MIX | Seis etapas all-pass por canal, barrido por LFO, fase de 90° entre canales |
| 09 | FLANGER | RATE, DEPTH, FEEDBACK, MIX | Retardo modulado de 4.5 ms ±1.5 ms, realimentación bipolar |
| 10 | TREMOLO | RATE, DEPTH, SHAPE, MIX | Modulación de amplitud; SHAPE va de seno a triángulo y a cuadrado; gain suavizado 3 ms |
| 11 | BITCRUSH | BITS, RATE, MIX, LEVEL | Sample-and-hold con reducción de frecuencia de muestreo y cuantización de bits |
| 12 | TAPE SAT | DRIVE, BIAS, SAT, WOW, FLUTTER, MIX | Saturación tanh con sesgo, DC blocker y retardo modulado por wow (0.6 Hz) y flutter (9 Hz) |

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
| Distortion DRIVE | 0 dB | 36 dB | lineal en dB |
| Distortion TONE | 1.2 kHz | 12 kHz | logarítmica |
| Fuzz FUZZ | 20 dB | 50 dB | lineal en dB |
| Fuzz TONE | 800 Hz | 8 kHz | logarítmica |
| Fuzz BIAS | -0.3 | +0.3 | lineal (bipolar) |
| Compressor THRESH | -48 dB | 0 dB | lineal en dB |
| Compressor RATIO | 1:1 | 20:1 | potencia 1.5 |
| Compressor ATTACK | 0.5 ms | 100 ms | logarítmica |
| Compressor RELEASE | 10 ms | 1000 ms | logarítmica |
| Compressor MAKEUP | 0 dB | 24 dB | lineal en dB |
| Phaser RATE / Flanger RATE | 0.05 Hz | 10 Hz / 5 Hz | logarítmica |
| Phaser DEPTH | 0 oct | 3 oct | lineal |
| Flanger DEPTH | 0 ms | ±1.5 ms | lineal |
| Feedback de phaser y flanger | -0.85 / -0.9 | +0.85 / +0.9 | lineal (bipolar) |
| Tremolo RATE | 0.5 Hz | 20 Hz | logarítmica |
| Bitcrush BITS | 1 bit | 16 bits | lineal, redondeada |
| Bitcrush RATE | 1/32 de la frecuencia | frecuencia completa | logarítmica |
| Tape DRIVE | 0 dB | 12 dB | lineal en dB |
| Tape BIAS | -0.08 | +0.08 | lineal (bipolar) |
| Tape WOW / FLUTTER | 0 ms | 3 ms / 0.3 ms | lineal |

Se puede escribir un valor a mano en cualquier control: `75` o `75%`.

**Compatibilidad:** los estados guardados con la versión 0.1 se convierten al cargarlos, así que suenan igual. Los estados de la 0.2 cargan sin cambios: los parámetros nuevos toman su valor por defecto. Los IDs de parámetro de los cuatro primeros pedales no han cambiado, por lo que sus automatizaciones siguen apuntando al mismo control.

## Estructura

```
CMakeLists.txt                     Proyecto CMake; descarga JUCE 8.0.4 con FetchContent
Source/
  Effects.h                        Tabla de efectos: nombres, IDs, valores por defecto y posición de los knobs
  Parameters.h                     Parámetros generados desde la tabla, orden de la cadena
  PluginProcessor.{h,cpp}          Procesado (12 slots con fundido), cadena, estado, presets
  PluginEditor.{h,cpp}             Interfaz principal
  Presets.{h,cpp}                  Presets de fábrica
  Mapping.h                        Conversión 0–100% -> unidades DSP
  dsp/Common.h                     Utilidades: lowpass de un polo, DC blocker, línea de retardo
  dsp/Overdrive.h  dsp/Chorus.h  dsp/Delay.h  dsp/Reverb.h
  dsp/Distortion.h  dsp/Fuzz.h  dsp/Compressor.h  dsp/Phaser.h
  dsp/Flanger.h  dsp/Tremolo.h  dsp/Bitcrusher.h  dsp/TapeSaturation.h
  ui/PedalTheme.h                  Identidad de cada pedal (color, textura, LED)
  ui/Textures.h                    Texturas procedurales (generadas una vez, en mosaico)
  ui/StompLookAndFeel.h            Knobs con escala, fader, botones y combo
  ui/PedalComponents.h             Footswitch, LED y display LCD
  ui/PedalPanel.h                  Pedal completo: caja, tornillos, knobs, LCD, footswitch
  ui/PedalboardView.h              Pedalera con scroll horizontal (4 pedales visibles si caben)
Tests/
  StateRoundTrip.cpp               Tests headless: escala, estado, migración, los 12 efectos
.github/workflows/build-windows.yml  Compilación en Windows + tests + artifact (+ Release en tags v*)
```

Para añadir un pedal nuevo: crear `dsp/<Nombre>.h`, añadir su entrada a `EffectType` y a `effectTable()` en `Effects.h`, sus conversiones en `Mapping.h`, su tema en `ui/PedalTheme.h` y su caso en `PluginProcessor.cpp` (`runEffect`) y en `PluginEditor.cpp` (`detailText`). Los IDs son permanentes: no se renombran nunca.

## Compilar en Windows

Requisitos: Visual Studio 2022 (carga de C++ para escritorio), CMake 3.22+ y Git.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target STOMIX_VST3
```

El bundle queda en `build/STOMIX_artefacts/Release/VST3/STOMIX Alpha.vst3`. Copia la carpeta `.vst3` a `C:\Program Files\Common Files\VST3\` y reescanea los plugins en FL Studio. Insértalo en un **Mixer Insert** (estéreo).

## CI / Releases

- Cada `push` a `main` y cada Pull Request compila el VST3 en `windows-2022`, ejecuta el test de ida y vuelta de estado (`STOMIX_StateTest`), valida el plugin con pluginval (nivel 5) y sube el bundle como artifact de GitHub Actions llamado `STOMIX-Windows-VST3`.
- Un tag `vX.Y.Z` además publica una **Release** (pre-release) con `STOMIX-Windows-VST3.zip`.

### Convención de entrega (no cambiar)

- Los artifacts contienen **solo el bundle `STOMIX Alpha.vst3`**, sin zip dentro. Al descargar el artifact de GitHub ya obtienes el zip de Actions y dentro está el plugin, sin carpetas duplicadas.
- El zip de la Release contiene **un único nivel**: `STOMIX Alpha.vst3/`. Se descomprime directamente en `C:\Program Files\Common Files\VST3\`.

## Notas de la Alpha

- Sincronización a BPM: no implementada (no es obligatoria en esta versión).
- Global Bypass: no implementado en esta versión.
- Oversampling: no implementado. La distorsión, el fuzz, el bitcrusher y la saturación pueden generar aliasing en agudos con los valores más altos. Candidato para la siguiente versión.
- Bitcrusher: el lowpass antes del sample-and-hold limita el aliasing, pero no lo elimina por completo; es parte del carácter del efecto.
- Reverb: Freeverb no tiene controles de size y decay separados, así que SIZE y DECAY se combinan en su tamaño de sala (DECAY pesa más).
- Los pedales desactivados no se procesan; al activarlos o desactivarlos hay un fundido de 30 ms.
- Solo se admiten buses estéreo.
- La pedalera se ve con scroll horizontal cuando la ventana es estrecha; el ancho mínimo de cada pedal es de 200 px.

## Hoja de ruta (pendiente)

Plan aprobado el 28/12: ampliar de 12 a 22 pedales en fases, publicando en `main` solo lo que pasa el CI.

- [x] Global Bypass (botón en el pie, crossfade de 30 ms; el Master sigue aplicándose).
- [ ] Medidores de entrada y salida.
- [ ] Pedales nuevos: Vibrato, Ring Modulator, Auto Wah, EQ, Rotary, Reverse Delay, Pitch Shifter, Harmonizer, Granular, Glitch / Stutter.
- [ ] Sincronización con el tempo del host (Reverse Delay y Glitch).
- [ ] Cadena de 22 slots con migración de estados antiguos.
- [ ] Optimización, consumo de CPU y revisión final.
- [ ] **Navegador de pedales, categorías y búsqueda: después de tener los 22 pedales funcionando.** Pedido explícito del usuario, no olvidar.

Pruebas en FL Studio y escucha de audio: las hace el usuario.

## Decisiones técnicas

- **Pitch Shifter:** vocoder de fase con bloqueo de fase (STFT de 2048 muestras, solape del 75 %). Sin librerías externas. Añadirá latencia, que hay que declarar al host.
- **Harmonizer:** detección de tono monofónica (YIN) y tres voces generadas con el mismo motor de Pitch Shifter. No se promete polifonía.
- **Global Bypass:** con el bypass activo la cadena no se procesa. El Master sigue aplicándose a la entrada.
