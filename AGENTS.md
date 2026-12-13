# Fingersonic Guitar development contract

Read README.md, docs/developer/HARDWARE_MODELS.md, hardware/boards.json and PCB_GPIO_Pinout.md before generating firmware.

- Identify hardware in the official Setting > About menu. If About is absent, select A.
- A uses MX5102 + MPR121 and long-press power-on. B uses HT5010 + MPR121, short-press power-on and double-press power-off.
- Select one model globally for the whole build. `FINGERSONIC_HW_MODEL=1` selects A, `=2` selects B. A is the fallback.
- GPIO4 is A STDBY input or B I2S MCLK output. GPIO8 is A power-state ADC or B charging ADC. Never combine these roles.
- B must start when supplied even if GPIO8 is low. B charging is calibrated GPIO8 >2500 mV. Generate B MCLK on GPIO4 at 256×Fs.
- Shared touch mapping is physical strings 6→1 = E1/E0/E3/E4/E6/E7. Upright small pads are left Down E2, right Up E5. Large pads are left Tempo E9, right Meter E8.
- Use the public board header and standard drivers. Serialize ADC access, initialize channels before attenuation, check driver errors and stream PCM silence between notes.
- Compile only an App0 application using the existing partitions.csv. Its application BIN must fit 0x200000 bytes. Install through the existing App1 Wi-Fi interface.
- Use an application-specific directory or NVS namespace. Preserve existing settings, SF2 resources and the system partition layout. Report mount errors without formatting the shared filesystem.
- The manufacturer SF2 engine is private. Integrate your own engine or decoder through standard PCM/I2S. The authorized recovery .sf2 file is resource data.
- App integration is optional. docs/developer/APP_INTERACTION.md defines framing, chord symbols, voicings, follow and settings. Report only capabilities actually implemented.
- Declare hardware model, dependencies, controls, recovery, build validation and physical test status. Model A and Model B need separate hardware checks.
- Refresh SHA256SUMS.txt when publishing files. The full examples contain copies of include/FingersonicBoard.h. Keep those copies byte-identical.
