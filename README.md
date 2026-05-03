BlueberryMSX 2.0 Plus
============
![blueberryMSX](http://i.imgur.com/Tnq9vSY.png "blueberry")

**BlueberryMSX-2.0Plus** is a Raspberry Pi port of [blueMSX](http://bluemsx.com/), originally distributed by [Meeso Kim](https://github.com/meesokim) and later updated for Raspberry Pi 4/400 by [matheusjgsantos](https://github.com/matheusjgsantos/BlueberryMSX-2.0plus).

This tree is a further update maintained by:

**MarTinX (martinx72@yahoo.com) / Retro Game Restore**

The current work focuses on modern Raspberry Pi OS, SDL2-only video output, and direct userspace GPIO support for the Retro Game Restore MSX cartridge slot board on Raspberry Pi 5 / Pi 500 class hardware.

Update Summary
--------------

Compared with the matheusjgsantos Raspberry Pi 4/400 version, this update cleans up several legacy paths and reworks the runtime around a simpler SDL2 + userspace GPIO design.

Major changes:

* Replaced the hand-written DRM/GBM/EGL/GLES video path with a clean SDL2 renderer backend.
  * The emulator now talks only to SDL2 for video.
  * SDL2 chooses the actual platform backend, such as `kmsdrm` on a tty or `x11`/`wayland` under a desktop session.
  * Direct `drmSetMaster`, `drmModeSetCrtc`, GBM surface handling, EGL context creation, and GLES shader rendering were removed from the main video path.

* Removed legacy display dependencies from the build.
  * `libdrm`, `libgbm`, `libEGL`, and `GLESv2` are no longer linked by the main binary.
  * Old direct-DRM test/backup files were removed.
  * `bluemsx.sh` no longer exports EGL/KMSDRM/GLES-specific SDL variables.

* Reworked MSX cartridge GPIO access for Raspberry Pi 5 / RP1.
  * Uses RP1 GPIO through `/dev/gpiomem0`.
  * Keeps GPIO mapped and owned for the emulator lifetime instead of repeated open/close operations.
  * Adds RP1 GPCLK0 setup for GPIO20 at approximately 3.579545 MHz when permission is available.
  * Cleans up GPIO and front-panel LED state on emulator exit.

* Improved physical cartridge performance.
  * Removed heavy per-access overhead from the MSXBUS path.
  * Reduced interrupt polling cost.
  * Added a conservative MSXBUS ROM cache, enabled by default.
  * Cache fills small 64-byte lines and avoids common mapper/SCC control windows so physical cartridges with bank switching or side-effect registers are less likely to break.
  * To disable cache for testing:
    ```
    MSXBUS_CACHE_DISABLE=1 ./bluemsx.sh
    ```

* Fixed shortcut handling.
  * SDL2 modifier values are no longer truncated.
  * `Alt+F10` and `Ctrl+F10` work correctly.
  * README shortcut behavior now takes priority over older conflicting shortcut profile entries.
  * Fixed a zero-length `diskChange` shortcut array that could corrupt neighboring shortcut fields.

* Fixed screenshot capture.
  * PNG headers now use fixed-width 32-bit fields, fixing broken PNG files on 64-bit systems.
  * Screenshot dimensions are now initialized safely.

* Improved scanline rendering.
  * Scanlines are drawn after SDL2 scales the frame, instead of darkening source lines before scaling.
  * This avoids turning one 240p source line into a thick dark band on 720p/1080p output.

* Fixed front LED and slot activity behavior.
  * Enabled the front LED update path.
  * Fixed slot 2 busy LED bookkeeping.
  * Avoided GPIO conflicts with the older Pi GPIO LED-shift path.

* Removed old bundled BCM2835 library trees and dependencies.
  * WiringPi/BCM2835 are no longer required for the current main path.

Current Status
--------------

The emulator runs from the command line with the same argument style as other blueMSX builds and currently targets the Retro Game Restore GPIO MSX cartridge slot board on Raspberry Pi 5 / Pi 500 class RP1 hardware.

The matheusjgsantos version targeted Raspberry Pi 4/400. This update does **not** currently focus on Pi 4 / CM4 / Pi 400 compatibility; that support can be added back later with a separate BCM GPIO backend after the Pi 5/RP1 path is fully settled.

Video is SDL2-only. The same binary can render through SDL2's `kmsdrm` backend on a tty or through desktop backends such as `x11`/`wayland`, depending on the runtime environment.

Shortcuts
---------

* Press **F12** to quit.
* Press **F11** to disable frame skipping.
* Press **F10**, **F9**, **F8** to set frame skipping to 1, 2, 3, respectively.
* Press **Alt+F10** to toggle scanlines.
* Press **Ctrl+F10** to toggle forced 4:3 aspect ratio.
* Press **F6** to soft reset.
* Press **F7** to take a screenshot.

Runtime Notes
-------------

Run the emulator with:

```
./bluemsx.sh
```

The launcher starts the emulator with both cartridge slots mapped to `msxbus`:

```
./bluemsx-pi /romtype1 msxbus /romtype2 msxbus
```

MSXBUS cache is enabled by default. To test without cache:

```
MSXBUS_CACHE_DISABLE=1 ./bluemsx.sh
```

GPIO20 GPCLK setup may require permission to access `/dev/mem`. If the emulator cannot set the clock, it prints a warning and continues. Depending on board configuration, cartridges may still work if the clock is already supplied externally or configured by the system.

How to Install on a New SD Card Image
-------------------------------------

Install Raspberry Pi OS Lite or Desktop, boot the Raspberry Pi, and configure networking.

Update packages:

```
sudo apt update
sudo apt upgrade -y
```

Install runtime dependencies:

```
sudo apt install -y git libsdl2-2.0-0
```

Make sure audio is enabled in `/boot/config.txt`:

```
[all]
dtparam=audio=on
```

Clone and run:

```
git clone https://github.com/martinx72/BlueberryMSX-2.0plus.git
cd BlueberryMSX-2.0plus
./bluemsx.sh
```

How to Build From Source
------------------------

Install development dependencies:

```
sudo apt install -y libsdl2-dev autoconf linux-libc-dev
```

Build:

```
make
```

The main binary is:

```
./bluemsx-pi
```

Clean build:

```
make clean
make
```

Known Issues / Future Work
--------------------------

* Pi 4 / CM4 / Pi 400 support should be revisited later with a separate BCM GPIO backend.
* GPIO20 clock setup is currently handled in userspace and may need a cleaner device-tree or system-level configuration.
* Keyboard mapping is improved enough for current testing, but the SDL2 input path still carries legacy blueMSX/Raspberry Pi assumptions.
* More physical cartridges should be tested, especially special mappers, SCC cartridges, and cartridges with unusual side effects.
* The conservative MSXBUS cache is intentionally cautious. It can be tuned further after testing more cartridges.

Credits
-------

* blueMSX project: original emulator core.
* Meeso Kim: original Raspberry Pi / MSX slot work.
* matheusjgsantos: Raspberry Pi 4/400 BlueberryMSX-2.0plus update and SDL2 migration base.
* MarTinX (martinx72@yahoo.com) / Retro Game Restore: current SDL2-only, Raspberry Pi 5/RP1, MSXBUS GPIO/cache, shortcut, screenshot, LED, and cleanup updates.
