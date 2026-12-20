# StickS3 Freedoom

To our knowledge, this is the world's first playable port of the DOOM engine for M5StickS3. It uses game data from Freedoom.

Play all nine maps of **Freedoom: Phase 1, Episode 1** on the M5Stack StickS3. Tilt to turn, hold B to walk and press A to fire. The game fits in 8 MB of flash and runs without a microSD card or an external controller.

[Install in browser](https://zabubit.github.io/StickS3-Freedoom/) · [microSD pack](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.3.0/StickS3-Freedoom-v0.3.0-microSD.zip) · [Quick start](#quick-start) · [Download firmware](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.3.0/StickS3-Freedoom.bin) · [Controls](#controls) · [E1M1 route](E1M1.png) · [Builds](https://github.com/ZabuBit/StickS3-Freedoom/actions/workflows/build.yml)

[![Freedoom running on a real M5StickS3](demo.gif)](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.2.0/StickS3-Freedoom-demo.mp4)

[Watch the full demo (MP4, 1:31)](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.2.0/StickS3-Freedoom-demo.mp4) · [Damir’s portfolio](https://github.com/ZabuBit)

**v0.3.0 Beta** adds 19 sound effects, adjustable volume, four manual display orientations and optional microSD support for 36 maps with music. The video shows the original v0.2.0 build. A full playthrough is unverified. Game saves are unavailable.

## Quick start

1. Check your board. This build targets the M5Stack StickS3 K150 with 8 MB flash and 8 MB OPI PSRAM. It includes all nine Episode 1 maps from Freedoom: Phase 1. No microSD or extra WAD is needed.
2. Connect it with a USB data cable. Close any serial monitor. Install Python 3 and run `python -m pip install "esptool>=5,<6"`. Run `python -m serial.tools.list_ports -v` and identify the StickS3 port. Replace COM27 below with that port.
3. Download [StickS3-Freedoom.bin](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.3.0/StickS3-Freedoom.bin). Check it against [SHA256SUMS](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.3.0/SHA256SUMS). The full image replaces the existing application, partitions and flash data. Back up your board first. From the download directory run

    ```sh
    python -m esptool --chip esp32s3 --port COM27 --no-stub read-flash 0 0x800000 stick-backup.bin
    ```

4. Once the backup finishes, flash the full image at address 0. Leave USB connected until verification and reset finish.

    ```sh
    python -m esptool --chip esp32s3 --port COM27 --no-stub --after watchdog-reset write-flash -z 0x0 StickS3-Freedoom.bin
    ```

5. Hold the screen in landscape at a comfortable angle and tap A to start. Tilt to turn, hold B to walk, tap B to use a switch or door, and press A to fire. Four quick B taps open the menu. In the menu, hold B and press A to recenter.

## Optional microSD

1. Download the [v0.3.0 card pack](https://github.com/ZabuBit/StickS3-Freedoom/releases/download/v0.3.0/StickS3-Freedoom-v0.3.0-microSD.zip) and extract the FREEDOOM folder to the root of a FAT32 card. Check for /FREEDOOM/EXTRA.DAT and 36 PCM tracks.
2. With power off, connect a 3.3 V logic SPI module. Use G8 for DO/MISO, G1 for CLK, G2 for DI/MOSI and G7 for CS. Connect ground and power according to the module specifications.
3. For different pins, tap B at startup, join StickS3-Setup using the displayed password and open http://192.168.4.1 on your phone. Choose four distinct GPIOs and save. Settings persist across reboots.
4. Tap A to start. With the correct pack the display shows SD / 36 MAPS. Open the game menu and select New Game to choose an episode. A missing or mismatched data file starts the internal episode with sound effects. Power off before removing the card.

## Controls

Hold B at startup for settings. Tap B to switch between VOLUME and ROTATION, then A to select. A increases and B decreases by 5% or 90°. Hold B to save and exit. Rotation is manual.

| Action | Input |
| --- | --- |
| Start | Press and release A |
| Turn | Tilt left or right |
| Walk forward | Hold B for at least 180 ms. Release to stop. |
| Fire | Press A, including while walking |
| Open a door or activate a switch | Face it and tap B once |
| Open the main menu | Tap B four times. Keep each press under 180 ms and gaps at or below 330 ms. |
| Navigate the menu | Tilt to select, press A to confirm or B to go back |
| Recenter the tilt controls | In the menu, hold B, press A and release both buttons |

A single B tap takes effect after a short delay while the game checks for the menu shortcut.

## How to finish E1M1

[Open the first map with the route marked in cyan](E1M1.png). From **START**, cross the trench and follow the arrows. Face each door at **1** and **2** and tap B. Go through the **EXIT** door at **3**, then tap B at the switch marked **4** to finish. You can skip the blue key.

## Build from source

Install Python 3, Arduino CLI, the `esp32:esp32` core 3.3.12, M5Unified 0.3.1 and M5GFX 0.3.1. See the [build workflow](.github/workflows/build.yml) for the exact dependencies.

Extract `freedoom1.wad` from [Freedoom 0.13.0](https://github.com/freedoom/freedoom/releases/download/v0.13.0/freedoom-0.13.0.zip) into the repository root, alongside [pack.py](pack.py). Run these commands from that directory.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB,USBMode=hwcdc,CDCOnBoot=cdc,PSRAM=opi --build-path build StickS3Doom
python pack.py freedoom1.wad - build/StickS3Doom.ino.merged.bin
```

Flash **StickS3-Freedoom.bin** using the [quick start](#quick-start). The intermediate `merged.bin` lacks game data. The packer checks the bundled internal.dat against the original episode. Replace the dash with the extracted FREEDOOM directory to verify all four episodes and check the audio files. See [BUILD.md](BUILD.md) to regenerate data.

## About the port

If you know of an earlier port, please [share a link](https://github.com/ZabuBit/StickS3-Freedoom/issues).

The port builds on [M5Doom](https://github.com/vs4vijay/M5Doom/tree/fc601639494e089702a1ada082eb51aaafc03722) and doomgeneric. The StickS3 version scales the 320 × 200 view to 240 × 135, uses the accelerometer and two buttons for input, allocates memory in PSRAM and decompresses resources from flash on demand. It skips the demo loop and starts on E1M1.

## Credits and licenses

The engine and port are distributed under [GPL v2](LICENSE). Include the corresponding source, licenses and attribution notices when redistributing the firmware.

- [Freedoom license](Freedoom-LICENSE.txt) and [contributors](Freedoom-CREDITS.txt)
- [M5Unified license](M5Unified-LICENSE.txt) and [M5GFX license](M5GFX-LICENSE.txt)

- [TimGM6mb notices](TimGM-notices.txt) for the SoundFont used to render music from Freedoom MIDI tracks.
