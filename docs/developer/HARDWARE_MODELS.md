# Hardware Models A and B

Power on Fingersonic Guitar, hold the encoder to open Setting, then open About to read the hardware model. If the menu has no About item, choose Model A. The power control and the encoder push switch serve different purposes. The manufacturer's power-control gestures are listed below.

| Item | Model A | Model B |
|---|---|---|
| Power on | Long press the power control | Short press the power control |
| Power off | Original A power-control operation | Double press the power control |
| DAC | MX5102 | HT5010 |
| Touch controller | MPR121 | MPR121 |
| GPIO4 | STDBY digital input | I2S MCLK output, 256 × sample rate |
| GPIO8 | Soft-power state ADC input with pulldown | Charging-detect ADC input |
| GPIO2 | CHRG digital input | Unassigned in the B application pin map |
| Normal application start | Confirm the GPIO8 power state first | Initialize when the board is supplied |

![Model selection and GPIO differences](assets/hardware-models.png)

Choose the model before initializing peripherals. Reading GPIO8 does not identify a model. B's value changes with charging state. GPIO4 cannot be initialized as both STDBY and MCLK in the same build.

## Shared GPIO and electrodes

Both models use ESP32-S3, 16 MiB Flash, OPI PSRAM and a 160 × 80 ST7735S display. The GPIOs that stay common are listed in the [GPIO reference](../../PCB_GPIO_Pinout.md). Touch is read over I2C SDA11/SCL12. The MPR121 electrodes are the same on both models.

| Upright front control | MPR121 electrode |
|---|---:|
| String 6, low E | E1 |
| String 5, A | E0 |
| String 4, D | E3 |
| String 3, G | E4 |
| String 2, B | E6 |
| String 1, high E | E7 |
| Small pads, left Down / right Up | E2 / E5 |
| Large pads, left Tempo / right Meter | E9 / E8 |

The photo orientation is logo at the top and six strings vertical. E numbers belong to the MPR121. They are separate from ESP32 GPIO numbers. Each pad group has two discrete electrodes.

## Model A power and charging

Configure GPIO2 and GPIO4 as digital inputs. Interpret their board-observed levels together.

| GPIO2 CHRG | GPIO4 STDBY | State |
|---:|---:|---|
| 1 | 0 | Charging |
| 0 | 1 | Full after four consecutive valid confirmations |
| 0 | 0 | Idle |
| 1 | 1 | Fault |

Configure GPIO8 as an ADC input with pulldown. Use calibrated millivolts, sample about every 100 ms and allow startup after at least 2600 mV for 100 ms. Once initialization has completed, at most 2600 mV for 200 ms requests leaving full runtime. Skip failed/busy samples and restart their confirmation interval. Startup-load dips must not trigger shutdown during initialization. End notes and send a completed black LED frame before restarting into the A standby path.

Model A can keep the MCU supplied in charging standby. Releasing the power control in standby is separate from a cold boot. A firmware intended to reproduce this behavior must keep battery/display/power sampling available while audio and performance tasks are inactive.

## Model B power and charging

Initialize the full application when the board is supplied. Configure GPIO8 for calibrated ADC reads and interpret values strictly greater than 2500 mV as charging. A value of 2500 mV or below is non-charging. Sampling every 500 ms matches the current B implementation.

GPIO8 is a charge indicator on B. Using A's startup threshold on B can leave an unplugged instrument waiting indefinitely or stop audio when the charger is removed. GPIO4 belongs to the HT5010 I2S master clock. The B pin map provides no separate STDBY input, so it cannot report A's four charger states or independently confirm full charge from such a signal.

Short-press power-on and double-press power-off are the product's hardware power-control behavior. The published map does not expose a separate firmware power-latch output. Persist edits when confirmed or through background saving so a physical power-off can occur at any time.

## Audio output

Use ESP32-S3 as the I2S master. Both models use BCLK40, DOUT41 and WS/LRCLK42, Philips I2S, 44100 Hz and signed 16-bit stereo PCM. Interleave L0, R0, L1, R1. There is no audio DIN connection in this interface.

On A set `gpio_cfg.mclk = I2S_GPIO_UNUSED`. On B set `gpio_cfg.mclk = GPIO_NUM_4` and `clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256`. At 44100 Hz this gives 11.2896 MHz MCLK. MCLK and BCLK are different clocks. Use the same I2S peripheral to generate B's MCLK, BCLK, WS and data.

The current B application applies 8 dB software output gain. This is an application mixer choice, not a DAC initialization command. Start custom audio at low gain, limit PCM before conversion and validate loudness/headroom with the installed speaker and headphones.

## Board selection in code

Use [FingersonicBoard.h](../../include/FingersonicBoard.h) for pin constants and the model-specific power gate. The machine-readable [boards.json](../../hardware/boards.json) records both contracts. This repository's complete Arduino examples carry identical copies of the header so Arduino's sketch staging stays self-contained.

```cpp
// Use 1 for A, 2 for B. Set globally as a compiler flag for a multi-file sketch.
#define FINGERSONIC_HW_MODEL 2
#include "FingersonicBoard.h"
```

Prefer a global `-DFINGERSONIC_HW_MODEL=2` build flag over a define in only the .ino file. Each translation unit must use the same model. The example build scripts accept `-Hardware A` or `-Hardware B` and write to separate build folders. A is the fallback build choice, matching devices without About.

## Joystick and display

X6/Y5/SW7 are common. Read and store the actual center and eight directional samples. Recent Model B units use an updated joystick supplier. GPIO equality alone does not establish identical travel, center voltage or diagonal response. The current B configuration uses no X/Y swap or inversion before calibration.

The display is common to both models. Use ST7735 mini 160×80 initialization, rotation 3, column/row offsets 24/0, BGR order and inversion disabled. BL9 controls the backlight circuit. Share ADC access across battery, joystick and GPIO8. Keep a single display owner and refresh changed regions outside the audio task.

## App1 and official recovery

Both models use the installed App1 Wi-Fi uploader for App0 and SF2 uploads. Identify A/B before choosing an official App0 recovery file. An SF2 bank is audio data and does not select GPIOs. The preinstalled encoder cold-start entry is separate from normal power-control gestures. Follow [recovery instructions](../../recovery/README.md) for a genuine cold start and keep holding the encoder until App1 appears.

The app's optional ST snapshot can include `hardware=A` or `hardware=B`. Older firmware can omit this field. The About fallback above remains the user-facing selection rule.

## Bring-up sequence for a new application

1. Read About on the official firmware and select A/B. Set the board macro globally before compiling any source file.
2. Establish ADC serialization and input pullups. Configure GPIO4/8 only for the selected model. Check battery and joystick reads before adding audio tasks.
3. Start the display and mount the existing LittleFS without formatting. Use a separate directory or NVS namespace for your own data.
4. On A, confirm the soft-power request. On B, proceed with initialization regardless of charging state.
5. Probe MPR121 addresses 0x5A–0x5D, set 400 kHz and apply the per-electrode thresholds. Record all six strings and four pads individually.
6. Start I2S with the selected MCLK assignment and continuously stream silence. Then play a short, low-level tone. B's clock scope check is 11.2896 MHz at 44100 Hz.
7. Add your own audio engine, LED output, sequencer and optional App messages. Keep rendering and storage outside the audio task.
8. Build the App0 application BIN, check the 2 MiB limit and upload through the installed App1 Wi-Fi interface. Validate on the corresponding physical model.

## Verification record

The maps and examples have been checked against the supplied A/B project configurations. Compilation and host checks cover pin conflicts, power gating and example builds. Run the [hardware release checks](RELEASE_CHECKLIST.md) on each physical model before describing a release as device-tested.
