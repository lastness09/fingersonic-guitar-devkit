# Fingersonic GPIO and Electrode Reference

Identify the model in official Setting → About. If About is absent, choose A. Model A is MX5102 + MPR121 with long-press power-on. Model B is HT5010 + MPR121 with short-press power-on and double-press power-off. Read the [model guide](docs/developer/HARDWARE_MODELS.md) before initializing GPIO4 or GPIO8.

## GPIO by model

| ESP32-S3 GPIO | Model A | Model B | Electrical role |
|---|---|---|---|
| 0 | Boot strap | Boot strap | Preserve board wiring |
| 1 | Battery ADC | Battery ADC | Calibrated divider mV ×3 |
| 2 | CHRG input | Unassigned | B has no published CHRG input |
| 3 | Reserved | Reserved | Boot-related signal |
| 4 | STDBY input | I2S MCLK output | B requires 256×Fs |
| 5 | Joystick Y ADC | Joystick Y ADC | Calibrate each instrument |
| 6 | Joystick X ADC | Joystick X ADC | Shared ADC access |
| 7 | Joystick switch | Joystick switch | Pullup; pressed LOW |
| 8 | Soft-power ADC with pulldown | Charge-detect ADC | A ≥2600 mV/100 ms starts; B >2500 mV charges |
| 9 | TFT backlight | TFT backlight | HIGH enables drive circuit |
| 10 | TFT CS | TFT CS | SPI chip select |
| 11 | MPR121 SDA | MPR121 SDA | I2C; 3.3 V pullups |
| 12 | MPR121 SCL | MPR121 SCL | I2C; 400 kHz |
| 13 | TFT SCLK | TFT SCLK | SPI clock output |
| 14 | TFT MOSI | TFT MOSI | Write-only display data |
| 15 | Unassigned | Unassigned | Physical availability unconfirmed |
| 16–17 | Reserved | Reserved | Preserve existing board connections |
| 18 | TFT DC | TFT DC | Command/data output |
| 19 | USB D− | USB D− | Native USB data |
| 20 | USB D+ | USB D+ | Native USB data |
| 21 | TFT reset | TFT reset | Active LOW |
| 22–25 | Absent GPIO numbers | Absent GPIO numbers | ESP32-S3 numbering gap |
| 26–37 | Flash/OPI PSRAM reserve | Flash/OPI PSRAM reserve | Keep entire range reserved |
| 38 | Encoder CLK/A | Encoder CLK/A | INPUT_PULLUP |
| 39 | Encoder DT/B | Encoder DT/B | INPUT_PULLUP |
| 40 | I2S BCLK | I2S BCLK | DAC clock |
| 41 | I2S DOUT | I2S DOUT | DAC data input |
| 42 | I2S WS/LRCLK | I2S WS/LRCLK | DAC word clock |
| 43–44 | Debug UART reserve | Debug UART reserve | Preserve platform wiring |
| 45–46 | Boot reserve | Boot reserve | Preserve platform wiring |
| 47 | Encoder switch | Encoder switch | Pullup; LOW pressed; cold-start recovery |
| 48 | LED DIN | LED DIN | 16 pixels; GRB |

Use 3.3 V logic and a common ground. A blank/unassigned function does not establish an exposed expansion header. MPR121 IRQ and audio DIN are unused. A has no audio MCLK output; B requires MCLK on GPIO4.

## Strings and slider electrodes

![Upright pad mapping](docs/developer/assets/sliders-electrodes.png)

E numbers are MPR121 channels, not MCU GPIOs. The following mapping is shared by A and B.

| MPR121 electrode | Upright front function |
|---:|---|
| E0 | String 5, A |
| E1 | String 6, low E |
| E2 | Small pads, left Down / Pitch Down |
| E3 | String 4, D |
| E4 | String 3, G |
| E5 | Small pads, right Up / Pitch Up |
| E6 | String 2, B |
| E7 | String 1, high E |
| E8 | Large pads, right Meter / Strum Up |
| E9 | Large pads, left Tempo / Strum Down |
| E10/E11 | Reserved |

Battery voltage is calibrated GPIO1 millivolts ×3 from the 200k/100k divider. A reads charging digitally on GPIO2/4 and power state on GPIO8. B reads charging on GPIO8 and uses GPIO4 as audio MCLK. See [boards.json](hardware/boards.json) for structured values, [FingersonicBoard.h](include/FingersonicBoard.h) for C++ constants and the [complete guide](FIRMWARE_DEVELOPMENT_GUIDE.md) for interfaces and recovery.
