# A/B Developer Kit Validation

Validation date 2026-12-14. These checks were run on the Windows development host with Arduino ESP32 Core 3.3.11, using the model macro globally and the fixed App0 partition layout. The dependency guide also retains the original 3.3.2 reproduction baseline. Compile and physically revalidate when changing a platform or library version.

## Complete Arduino builds

| Project | Model | Application BIN bytes | Compilation |
|---|---|---:|---|
| hardware_diagnostics | A | 420,576 | Passed |
| hardware_diagnostics | B | 420,432 | Passed |
| main2 | A | 471,664 | Passed |
| main2 | B | 471,440 | Passed |
| main3 | A | 452,960 | Passed |
| main3 | B | 452,816 | Passed |

All six artifacts were checked for the ESP32-S3 application header, model build flag, 2 MiB App0 size limit and the existing App0/App1 offsets, sizes and encryption flags. Build products stay outside the published source package. Use each project's build.ps1 with -Hardware A or -Hardware B to reproduce the corresponding application.

## Host checks

- A/B GPIO4 and GPIO8 ownership, shared touch orientation, startup/shutdown confirmation, invalid ADC samples and millisecond rollover passed compile-time C++ checks.
- All example board-header copies match the canonical public header. The structured board manifest passed the accompanying checks.
- FM Studio host checks passed for presets, saturation, voice release, tempo, swing, bank selection, recording, seven UI scenes and startup status scenes.
- Pea Defense host checks passed for game state, synthesized sounds, eight scenes and paused/running movement.
- Relative document/image links were checked. The authorized recovery SF2 is unchanged and no manufacturer SF2 engine source is included.

## Physical checks still required

No guitar was flashed during this documentation and example update. Verify each model's power-control gestures, battery/charging behavior, calibrated joystick, every touch electrode, TFT appearance, B MCLK, audio level and sustained operation on hardware. Use the release checklist to record those results before calling an application device-tested.

## USB Audio interface checks

The public `modules/usb_audio` bridge was checked with the actual bridge/queue implementation and host USB transport stubs for `FINGERSONIC_HW_MODEL=1` and `=2`. Queue bounds/wraparound, stereo, clipping, ±400 ppm clock drift, recording before computer-return mixing, stream reset and offline local audio checks pass. Run `python tests/UsbAudioHost.py A` and `python tests/UsbAudioHost.py B` using the Windows ESP-IDF Clang environment documented in the module README.

The matching private-engine Guitar USB Audio preview applications compile on Arduino ESP32 Core 3.3.11: A application BIN 1,460,784 bytes; B application BIN 1,459,712 bytes. Both fit the 2 MiB App0 partition. Their loadable ELF segments match a relink from retained application objects and library archives. The manufacturer engine is not part of the public tree. Physical Guitar A/B enumeration, latency and sustained duplex audio testing remain pending.
