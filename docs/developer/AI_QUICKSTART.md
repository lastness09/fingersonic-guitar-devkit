# Start a Firmware Project with an AI Coding Assistant

First read the model from the official firmware. Power on the guitar, hold the encoder to open Setting, then open About. If About is absent, select A. Give that model to the coding assistant before it generates GPIO initialization.

## Files to give the assistant

| File | What it supplies |
|---|---|
| [Hardware models](HARDWARE_MODELS.md) | A/B identification, power and audio differences |
| [boards.json](../../hardware/boards.json) | Structured GPIO, clock, power, touch and display values |
| [FingersonicBoard.h](../../include/FingersonicBoard.h) | C++ board constants and the model-specific power gate |
| [GPIO reference](../../PCB_GPIO_Pinout.md) | All GPIO reservations and upright electrode positions |
| [Peripheral examples](EXAMPLES.md) | Public ADC, MPR121, I2S, display and App1 APIs |
| [App protocol](APP_INTERACTION.md) | Optional MIDI/SysEx, chord symbols, exact voicings and follow messages |
| [Dependencies](DEPENDENCIES.md) | Reproducible public library versions |

The repository's [AGENTS.md](../../AGENTS.md) gives coding assistants the same model-selection constraints. [Hardware diagnostics](../../examples/hardware_diagnostics/README.md) is a small complete Arduino App0. [FM Studio](../../examples/main2/README.md) and [Pea Defense](../../examples/main3/README.md) show independent application and audio code.

## Example request

```text
Build an Arduino App0 firmware for my Fingersonic Guitar, hardware model B.
Read AGENTS.md, HARDWARE_MODELS.md, boards.json and FingersonicBoard.h first.
Use the published partition CSV and the existing App1 Wi-Fi update interface.

The application should be a synthesizer. The six strings trigger notes,
the joystick controls a filter, and the encoder controls volume.
Use your own oscillator engine and send continuous signed 16-bit stereo PCM.
Set FINGERSONIC_HW_MODEL=2 globally, generate MCLK4 at 256×44100 Hz,
and treat GPIO8 only as the charging input.

Include a visible model/version in About and a menu action that boots the
installed App1. Implement background saving in an application-specific NVS
namespace. Document the exact controls, dependencies, build command and
physical checks still needed.
```

For A, set the model to A and the macro to 1. Use the A power-state gate and charger inputs, with MCLK unused. Change the musical behavior to fit a sampler, groovebox, player, MIDI controller or remote. App interaction is optional. SF2 is a resource format, and the manufacturer's SF2 engine remains private.

## Global model selection

For Arduino CLI, add the model flag to C++ compilation without replacing the platform's board flags.

```sh
# B. For A use =1 and choose build/A for the output.
arduino-cli compile \
  --fqbn 'esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=cdc,CPUFreq=240,FlashMode=qio,FlashSize=16M,PartitionScheme=custom,DebugLevel=none,PSRAM=opi,LoopCore=1,EventsCore=1' \
  --build-property 'compiler.cpp.extra_flags=-DFINGERSONIC_HW_MODEL=2' \
  --build-path './build/B' './MyFirmware'
```

Put `partitions.csv` and the board header in the sketch. The complete examples already include them and offer `build.ps1 -Hardware A` / `-Hardware B`.

For ESP-IDF, include the public header in your component and set the macro for every participating target.

```cmake
idf_component_register(SRCS "main.cpp" INCLUDE_DIRS ".")
target_compile_definitions(${COMPONENT_LIB} PUBLIC FINGERSONIC_HW_MODEL=2)
```

The header contains standard C++ and can also be used in an IDF C++ component. Pure C implementations can read the same values from boards.json when generating their configuration. Use a matching LittleFS component for the existing data partition.

## Validate in stages

Start with inputs and charging, then I2S silence and a short low-level tone. Confirm B starts while unplugged and that GPIO4 carries MCLK. For A confirm startup/shutdown timing without mistaking initialization-load dips for power-off.

Check every electrode against the upright diagram and calibrate the actual joystick. Add the application behavior after these checks. Host contract checks can be run with `python tests/check_board_profiles.py --compiler <your-c++-compiler>`. Physical audio, touch, charging and power-control checks complete the [release checklist](RELEASE_CHECKLIST.md).

Upload only the selected model's App0 application BIN through App1 Wi-Fi. Check its size against 0x200000 bytes and label its hardware model. The [recovery guide](../../recovery/README.md) explains how to return to the official application and sound resources.
