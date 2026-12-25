## Freenove_7_Inch_Touchscreen_Monitor

A 7-inch MIPI-DSI capacitive touchscreen monitor for Raspberry Pi 5.

Read this in other languages: [English](readme.md) | [简体中文](readme_cn.md)

This display is a 7.0-inch 1024×600 touchscreen. Connect it to the DSI connector of a Raspberry Pi 5. Raspberry Pi is not included.

> Raspberry Pi® is a trademark of Raspberry Pi Foundation (https://www.raspberrypi.org/).

> Before using this product, please read the user manual carefully and operate according to the manual.

### Download

* **Use git command in console / terminal**

    Run following command to download all the files in this repository.

    `git clone --depth 1 https://github.com/Freenove/Freenove_7_Inch_Touchscreen_Monitor.git`

* **Manually download in browser**

    Click the green "Code" button, then click "Download ZIP" button in the pop-up window.  
    Do NOT click the "Open with GitHub Desktop" button, it will lead you to install Github software.

> If you meet any difficulties, please contact our technical team for help.

### Use

1. Download the files as above.
2. Unzip it if you download a zip file.
3. Please start with "Tutorial.pdf".
4. The driver install details of `install.py` are below.

### Support

Freenove provides free and quick customer support. Including but not limited to:

* Quality problems of products
* Problems of products when used
* Questions of learning and creation
* Opinions and suggestions
* Ideas and thoughts

Please send an email to:

[support@freenove.com](mailto:support@freenove.com)

We will reply within one working day.

### Purchase

Please visit the following page to purchase our products:

http://freenove.com/store

Business customers please contact us through the following email address:

[sale@freenove.com](mailto:sale@freenove.com)

### About

Freenove provides open source electronic products and services.

Freenove is committed to helping customers learn programming and electronic knowledge, quickly implement product prototypes, realize their creativity and launch innovative products. Our services include:

* Kits for learning programming and electronics
* Kits compatible with Arduino®, Raspberry Pi®, micro:bit®, etc.
* Kits for robots, smart cars, drones, etc.
* Components, modules and tools
* Design and customization

To learn more about us or get our latest information, please visit our website:

http://www.freenove.com

### Copyright

All the files in this repository are released under [Creative Commons Attribution-NonCommercial-ShareAlike 3.0 Unported License](http://creativecommons.org/licenses/by-nc-sa/3.0/).
You can find a copy of the license in this repository.

![markdown](https://i.creativecommons.org/l/by-nc-sa/3.0/88x31.png)

> It means you can use these files on your own derived works, in part or completely. But not for commercial use.

Freenove® brand and logo are trademarks of Freenove Creative Technology Co., Ltd. Must not be used without permission.

Other registered trademarks and their owners appearing in this repository:

Arduino® is a trademark of Arduino LLC (https://www.arduino.cc/).  
Raspberry Pi® is a trademark of Raspberry Pi Foundation (https://www.raspberrypi.org/).  
micro:bit® is a trademark of Micro:bit Educational Foundation (https://www.microbit.org/).  
Espressif® is a trademark of Espressif Systems (Shanghai) Co.Ltd (https://www.espressif.com/).

---

# Freenove 7inch-C DSI Panel — `install.py` Usage

`install.py` is the one-command front-end that installs the Freenove
7-DSI-TOUCH-C panel driver (EK79007 glass, 1024x600) on a Raspberry Pi 5.

## What it does

One run performs the following five steps, in order:

1. **Board check** — the panel is supported on a Raspberry Pi 5 only; any other
   board makes the script stop with exit code `1`.
2. **Build & install** — compiles the two kernel modules and the device tree
   overlay and deploys them. When `drivers/build/` is already complete and
   current, the compile is skipped and only the deploy runs. The install
   deploys this library's `panel-freenove-ek79007.ko` and
   `freenove-panel-regulator.ko` and overwrites the same-named
   `vc4-kms-dsi-freenove-panel-ek79007.dtbo`.
3. **config.txt** — asks which DSI connector the panel cable is in (`dsi0` /
   `dsi1`) and makes `/boot/firmware/config.txt` match exactly: commenting out
   wrong or conflicting lines and appending the correct ones at the end.
4. **Brightness launcher** — adds a click-to-run backlight slider entry to the
   desktop user's application menu. Before creating it, the script checks that
   the slider's dependency PyQt5 is importable by the desktop `python3` and
   installs the `python3-pyqt5` package when it is missing; this is non-fatal, so
   a failed install only warns and the rest of the run continues.
5. **Touch range guard** — deploys `drivers/touch-guard.py` and its systemd
   oneshot `drivers/touch-guard.service` and enables them, so a cold boot that
   left the GT911 on its default 4096 range is re-probed at start-up. It is a
   fallback for the kernel/overlay power fix and stays a no-op when that fix
   already works; `--remove-guard` takes it back out.

The script is idempotent (safe to re-run) and has no non-interactive mode: run
it from a terminal and answer the prompts.

## Requirements

- A Raspberry Pi 5 running the **64-bit** Raspberry Pi OS (Bookworm or Trixie).
  **This panel is supported on a Raspberry Pi 5 (BCM2712) only** — a Pi 3 / Pi 4
  will not drive it (see Notes for why), and `install.py` stops with exit code
  `1` on any other board. The image must be 64-bit: a Pi 5 boots an arm64 kernel
  even on the 32-bit image, and the panel's kernel modules cannot be built from a
  32-bit userland.
- Built and verified end to end (compile, load, display and touch) on the
  following Raspberry Pi OS images, both 64-bit. The exact Raspberry Pi Imager
  selections are captured in the `picture/` folder:
  - `picture/Raspberry Pi OS (64-bit)--Trixie.png` — Raspberry Pi OS (64-bit), Debian Trixie, kernel 6.18.65+rpt-rpi-2712
  - `picture/Raspberry Pi OS (Legacy, 64-bit)--Bookworm.png` — Raspberry Pi OS (Legacy, 64-bit), Debian Bookworm, kernel 6.12.109+rpt-rpi-2712
- Python 3 — the installer itself uses only the standard library.
- Root — run it with `sudo`.
- The backlight slider it launches (`drivers/brightness.py`) needs `python3-pyqt5`.

## Project layout

This repository is the **manual, out-of-tree** path: `install.py`
compiles the driver on the Pi and deploys it.
Everything is driven from `install.py`, which sits at the repository root; the
files it calls live under `drivers/` and `logo/`, while `picture/` and
`datasheet/` hold reference material:

```
Freenove_7_Inch_Touchscreen_Monitor/
├── install.py                         # the front-end you run
├── readme.md / readme_cn.md           # this documentation
├── drivers/                           # driver sources + what install.py deploys
│   ├── build.sh                       #   the build/deploy script
│   ├── Makefile                       #   kernel-module build rules
│   ├── panel-freenove-ek79007.c                       #   DRM panel driver source
│   ├── freenove-panel-regulator.c                     #   FNK0118C MCU (GPIO + backlight) source
│   ├── vc4-kms-dsi-freenove-panel-ek79007-overlay.dts #   device tree overlay source
│   ├── brightness.py                   #   the backlight slider
│   ├── touch-guard.py                  #   cold-boot touch range guard (fallback)
│   ├── touch-guard.service             #   its systemd oneshot unit
│   └── build/                          #   (generated) compiled .ko/.dtbo output
├── logo/
│   └── brightness.png                 # icon for the menu launcher
├── picture/                           # screenshots of the tested Raspberry Pi OS images
│   ├── Raspberry Pi OS (64-bit)--Trixie.png
│   └── Raspberry Pi OS (Legacy, 64-bit)--Bookworm.png
└── datasheet/                         # the panel's datasheet
    └── HXR070WSI30-2735.pdf
```

`build.sh` always works relative to its own folder, so `build/` is produced at
`drivers/build/` no matter where you call it from. `install.py` looks for the
sources, the artifacts and the launcher files in these folders automatically.

## Usage

```bash
sudo python3 install.py
```

## Command-line options

### Install flow

| Option | What it does |
|---|---|
| *(no option)* | Full interactive install: board check → build/deploy → `config.txt` → brightness launcher → touch guard → summary |
| `--reinstall` | Ignore the `drivers/build/` freshness check and force a full "compile + deploy" |
| `--ensure-pyqt` | Check PyQt5 for the brightness slider, install `python3-pyqt5` if it is missing, then exit |
| `--rotation X` | Set the display rotation directly (`0` / `90` / `180` / `270`) |
| `--swapxy` | Set the touch X/Y swap flag directly |
| `--invx` | Set the touch X-invert flag directly |
| `--invy` | Set the touch Y-invert flag directly |
| `--sizex N` / `--sizey N` | Set the touch coordinate range directly |

The `--rotation` / `--swapxy` / `--invx` / `--invy` / `--sizex` / `--sizey` flags only write `config.txt` (a boot-time override); the `.dts` is never modified and nothing is recompiled. `--ensure-pyqt` runs just the PyQt5 dependency check (and install) and then exits.

### Querying the current config (read-only)

`--screen` and `--touch` are pure queries. They read the current overlay
parameters from `config.txt`, show the `.dts` default for anything not set
there, change nothing, and exit (no board check, no build). To modify a value,
use the individual `--rotation` / `--swapxy` / `--invx` / `--invy` / `--sizex` /
`--sizey` flags above.

| Option | What it prints |
|---|---|
| `--screen` | The current display rotation (`0` / `90` / `180` / `270`) |
| `--touch` | The current touch config: `swapxy` / `invx` / `invy` on/off + the `sizex` / `sizey` coordinate range |

### Removing what was installed

Each option below performs only that cleanup and then exits; `--uninstall` runs
all of them. They take effect **immediately** (there is no preview mode).

| Option | What it removes |
|---|---|
| `--clean` | The generated `drivers/build/` and the root `__pycache__` directory |
| `--remove-overlay` | `vc4-kms-dsi-freenove-panel-ek79007.dtbo` from `/boot/firmware/overlays/` |
| `--remove-config` | The Freenove `dtoverlay` lines this installer added to `config.txt` (your own `dtoverlay=vc4-kms-v3d` is left untouched) |
| `--remove-menu` | The brightness launcher and its copies in `~/.local/share/applications/` |
| `--remove-guard` | Disable and delete the touch range guard (`freenove-touch-guard.service` and `/usr/local/bin/freenove-touch-guard.py`) |
| `--uninstall` | All of the above |

## Exit codes

| Code | Meaning |
|---|---|
| `0` | Success |
| `1` | Unsupported hardware (not a Raspberry Pi 5) |
| `2` | An error |
| `3` | The user cancelled |

## Notes

- **Pi 5 only — why a Pi 4 stays dark** — the overlay binds the panel to the
  Pi 5 (BCM2712) display path: the on-panel MCU / GT911 touch are grafted onto
  `&i2c_csi_dsi` and the DSI host onto `&dsi1`. A Pi 4 (BCM2711) routes its DSI
  display connector, CSI and I2C differently, so on that board the MCU at I2C
  `0x45` never appears, the regulator / panel drivers have nothing to bind to,
  and the power-up + DCS init sequence that lights the panel never runs. This is
  a hardware / device-tree difference, not something a newer OS image fixes.
- **Reboot to apply** — the overlay and `config.txt` changes take effect after
  `sudo reboot`.
- **After a kernel upgrade** — once you run `apt full-upgrade`, the compiled
  modules no longer match the running kernel; re-run `sudo python3 install.py`
  to rebuild them.
- **Brightness launcher** — it starts `brightness.py` in the background
  (`Terminal=false`). `brightness.py` writes the backlight through `sudo tee`,
  so a click only changes the brightness when `sudo` is already cached or the
  command is configured passwordless (NOPASSWD).
- **PyQt5 for the slider** — the brightness launcher needs PyQt5, provided by
  the `python3-pyqt5` apt package. Step 4 checks that the desktop `python3` can
  import it and installs the package when it cannot (needs sudo; a failure only
  warns and never aborts the install). To run just that check:
  `sudo python3 install.py --ensure-pyqt`.
- **Touch range guard** — a cold-boot fallback installed as
  `freenove-touch-guard.service`. Once the kernel/overlay raises IOVCC before
  the touch probes, it reads the correct 1024x600 range at boot and does nothing;
  it only re-binds the touch driver when a cold boot left the GT911 on its 4096
  power-on default. Inspect it with `systemctl status freenove-touch-guard.service`
  and `sudo python3 /usr/local/bin/freenove-touch-guard.py --probe`; remove it
  with `sudo python3 install.py --remove-guard`.
- **GT911 I2C address** — the overlay declares both `0x5d` and `0x14`. The
  unused address is expected to fail probe.
