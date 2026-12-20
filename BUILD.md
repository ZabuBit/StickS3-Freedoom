# Building v0.3.0

Use Python 3, Arduino CLI, esp32:esp32 3.3.12, M5Unified 0.3.1 and M5GFX 0.3.1. Run from this directory. Use freedoom1.wad from Freedoom 0.13.0. The generated header files and internal.dat are included. Keep the matching microSD/FREEDOOM directory alongside the project.

### Regenerate the data only if needed

    python -m pip install numpy mido tinysoundfont zopfli
    python effects.py freedoom1.wad
    python music.py freedoom1.wad TimGM6mb.sf2 ../microSD/FREEDOOM
    python resources.py freedoom1.wad ../microSD/FREEDOOM/EXTRA.DAT

Use TimGM6mb.sf2 from the Debian timgm6mb-soundfont package. Music uses signed mono 8-bit PCM at 16 kHz. Existing tracks are skipped. The packer builds two directories. Common assets are stored in internal flash. In the extended directory bit 29 marks an offset on SD, and bit 30 marks a compressed flash asset. Keep CardHash.h and EXTRA.DAT together.

### Build and validate

    arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB,USBMode=hwcdc,CDCOnBoot=cdc,PSRAM=opi --build-path build StickS3Doom
    python pack.py freedoom1.wad ../microSD/FREEDOOM build/StickS3Doom.ino.merged.bin

Only the resulting StickS3-Freedoom.bin contains the internal episode. The intermediate merged image is incomplete. Check SHA256SUMS before flashing.
