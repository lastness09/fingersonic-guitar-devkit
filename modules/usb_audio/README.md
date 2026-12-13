# Stereo USB Audio bridge

Reusable public App0 interface; no SF2 engine is included. See [USB Audio integration](../../docs/developer/USB_AUDIO.md).

Copy the four UsbAudio files into your sketch. Select one hardware profile globally, initialize your model's I2S output at 44.1 kHz stereo, call `usbAudioBegin()` once, then call `usbAudioProcess(left, right, frames)` before writing each block to I2S. Pass floating-point PCM in [-1,1] and at most DMA_BUFFER_LEN frames (256 by default) per call. The processing function modifies the monitor buffers in place.

The recording feed is taken before host playback is mixed into the monitor. A bounded queue decouples recording from I2S. The playback queue performs interpolation with bounded clock correction and a fade after underrun/reconnect. Queue overflow drops new frames rather than blocking the instrument audio task. A stream enable/change resets the corresponding queue. Keep one audio producer and one USB callback consumer per queue; do not call the process function concurrently.

The caller owns I2S, MCLK, power handling and recovery. Run a continuous audio task, including blocks of silence, even with no held notes. Handle the false return from `usbAudioBegin()` by continuing local I2S audio and reporting a USB initialization error. The fixed preview VID/PID values are experimental; do not treat them as a commercial USB identifier allocation.

Requires Arduino ESP32 Core **3.3.11**, native USB-OTG/TinyUSB mode, and CDC/MSC/DFU-on-boot disabled. The bridge creates audio recording/playback interfaces only. Do not add the default custom USB MIDI descriptors to the same application. USB firmware flashing is not part of this project: install App0 through the existing App1 Wi-Fi updater.

Host checks compile the actual bridge and queue code with USB transport stubs. On Windows with the ESP-IDF Clang compiler used by the other host checks, run `python tests/UsbAudioHost.py A` and `python tests/UsbAudioHost.py B` from the repository root. These checks exercise queues, stereo, clipping, clock drift, playback/capture routing and offline behavior. They do not emulate USB descriptors or replace physical Guitar A/B and computer testing.
