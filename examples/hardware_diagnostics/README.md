# Hardware Diagnostics for A and B

This small App0 example reads the shared MPR121, joystick, encoder, battery and the selected model's charging interface. It streams silence through I2S and plays a 150 ms, low-level 440 Hz tone when you send `t` over the serial monitor. Send `u` to enter the installed App1 Wi-Fi uploader. This example uses standard public drivers and has no SF2 engine dependency.

Identify your instrument in official Setting → About before installing. If About is absent, select A. In `FingersonicBoard.h`, the default is 1 for A. Use 2 for B or build with a global `-DFINGERSONIC_HW_MODEL=2` flag. See the [model guide](../../docs/developer/HARDWARE_MODELS.md).

Install Arduino ESP32 Core 3.3.2, Adafruit MPR121 1.1.3 and Adafruit BusIO 1.17.4. Use the supplied partition CSV and the board settings in the [development guide](../../FIRMWARE_DEVELOPMENT_GUIDE.md). The serial monitor runs at 115200. CDC is a development console. Installation uses App1 Wi-Fi.

```powershell
./build.ps1 -Hardware A
./build.ps1 -Hardware B
```

Only install the corresponding `build/A/hardware_diagnostics.ino.bin` or `build/B/hardware_diagnostics.ino.bin` through App1. Check its byte size against 0x200000. Preserve the original sound bank and data files.

On A, the runtime waits for calibrated GPIO8 power confirmation. On B it starts immediately, including on battery power when GPIO8 is low. B's charge input is strictly greater than 2500 mV, and audio MCLK is GPIO4. A uses GPIO2/4 for charger state and no MCLK output. The diagnostics loop is the sole ADC owner.

Touch each string and pad and compare the hexadecimal mask with the [electrode table](../../PCB_GPIO_Pinout.md). Disconnect/reconnect charging power and check charging behavior independently from power state. The tone tests output, while a scope can confirm B's 11.2896 MHz MCLK at 44100 Hz. Physical testing on each model completes hardware validation.
