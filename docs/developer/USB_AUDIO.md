# USB Audio development

Build your own recorder, backing-track player, synth or sampler around the public [stereo USB Audio bridge](../../modules/usb_audio/README.md). The manufacturer SF2 engine remains private. You can supply your own PCM generator or decoder without using it.

## Model selection and PCM boundary

Identify the instrument in official Setting > About; no About means A. Apply FINGERSONIC_HW_MODEL=1 for A or 2 for B to every C++ source file. The bridge names its USB device Fingersonic_Guitar_UAC_A or Fingersonic_Guitar_UAC_B accordingly. See [hardware models](HARDWARE_MODELS.md) before initializing I2S.

| Interface | Model A | Model B |
|---|---|---|
| Local sample format | 44.1 kHz, 16-bit stereo | 44.1 kHz, 16-bit stereo |
| BCLK / DATA / WS | GPIO40 / 41 / 42 | GPIO40 / 41 / 42 |
| MCLK | Unused; GPIO4 is STDBY input | GPIO4, 256×Fs = 11.2896 MHz |
| GPIO8 | Power-state ADC | Charging ADC; never a startup gate |
| Firmware installation | Existing App1 over Wi-Fi, App0 only | Existing App1 over Wi-Fi, App0 only |

Initialize your own model-specific I2S output, then call `usbAudioBegin()`. For each audio block of at most 256 frames, fill left/right float buffers in [-1,1], apply your desired instrument effects, call `usbAudioProcess(left,right,frames)`, convert the resulting buffers to interleaved signed 16-bit PCM, and write them to I2S. Apply any final Model B monitor gain after the USB recording tap if you intend recording to remain independent of the local output compensation.

USB recording receives the instrument/effects signal before the computer return is added. Computer playback is mixed into the local monitor at a 0.5 gain factor. It is excluded from the recording feed. This prevents a direct digital feedback path through the USB return. It does not prevent acoustic feedback or feedback created elsewhere in a host application's routing.

## Build and host setup

Pin Arduino ESP32 Core **3.3.11** for this module: it uses that version's USBAudioCard API. Choose ESP32S3 Dev Module, native USB-OTG (TinyUSB), 240 MHz, QIO 16 MB, OPI PSRAM and the original custom partition table. Disable CDC, MSC and DFU on boot. Keep the App0 application within 0x200000 bytes. Use no custom MIDI descriptors in this audio-only example. BLE MIDI and optional App messaging can be implemented separately.

Connect a USB data cable and choose the matching Fingersonic Guitar UAC device for both input and output. Set the recording application's session to 44,100 Hz and stereo. Use the two device inputs to record your instrument and the device output for computer playback. OS enumeration, sample-format selection, reconnect/suspend behavior, latency, underruns and prolonged simultaneous playback/recording must be verified on both physical hardware models before marking a release as device-tested. No proprietary host driver or ASIO package is supplied here.

The bridge's queue and routing host tests pass for both compile-time model selections. Guitar USB Audio community preview application BINs also compile with Core 3.3.11. Physical Guitar/host testing remains pending. A compile result is not a device test. The full preview applications retain the existing internal sound workflow; the public module is an independent PCM/USB boundary and does not expose that engine.

## Storage and recovery

Use a separate application settings namespace. Preserve SF2 resources and the original partitions. Never format the shared filesystem on mount failure. USB Audio data transfer is separate from firmware installation: upload only the matching application BIN through preinstalled App1 Wi-Fi. [Official firmware and sound-library restoration](http://update.fingersonic.cn/FingersonicGuitarUploader/) lets users return to the original instrument. The [Fingersonic Uploader for macOS and Windows](https://fingersonic.net/blogs/apps/fingersonicuploader-upload-custom-sounds-to-your-fingersonic) also supports firmware and SF2 uploads. Linux developers can implement the documented [App1 HTTP interface](../../FIRMWARE_DEVELOPMENT_GUIDE.md#172-uploader-and-http-settings).

Website: https://fingersonic.net · Support: support@fingersonic.net
