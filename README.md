<p align="center"><img src="distro/config/includes.chroot/usr/share/gos/logo/gos-logo.svg" width="96" alt="GOS logo"></p>

<h1 align="center">GOS</h1>
<p align="center"><b>A clean, light and beautiful desktop operating system for every PC.</b></p>

GOS is a free, open-source operating system with a polished macOS-style desktop. It is built to stay fast on older and low-end computers. Under the hood it runs on Debian 13 and the Linux kernel. That gives it support for almost all PC hardware and access to thousands of free apps.

## Features

| | |
|---|---|
| **macOS-style desktop** | Top menu bar, a dock with magnification, window buttons on the left, frosted blur, smooth open/close animations |
| **Spotlight & Launchpad** | `Super+Space` searches everything; `F4` shows all apps in a full-screen grid |
| **Dynamic wallpapers** | Original wallpapers that switch between day and night versions with Light/Dark mode |
| **Customisable** | GOS Settings: Light/Dark/Auto mode with a schedule, 8 accent colours, wallpapers with rotation, dock size and position, magnification, menu bar, window buttons, app switcher style, open/close and minimize animations, blur, transparency, shadows, corner roundness, font and text size, scaling, lock screen and power |
| **Lightweight** | XFCE + picom, about 500 MB of RAM at idle. Low-end mode turns off effects automatically on PCs with less than 3 GB of RAM |
| **Cove browser** | Cove is the default browser and is built for Linux from its own source (Widevine included). Firefox ESR is the fallback |
| **LibreOffice** | Writer, Calc, Impress and Draw open and save Microsoft Office files |
| **Windows apps** | Double-click `.exe`/`.msi` files to run them with Wine (most apps work, but not all) |
| **Linux apps** | Everything in Debian's repository |
| **Runs on almost any PC** | Any 64-bit PC with BIOS or UEFI, firmware for common Wi-Fi/graphics/sound chips included |

**What GOS does not do:** it cannot run macOS apps. 32-bit-only (i386) CPUs are not supported, because Debian 13 dropped them.

## System requirements

- 64-bit (x86-64) processor
- 2 GB RAM minimum (4 GB recommended)
- 20 GB of disk space
- A USB stick of 8 GB or more, for installation

## Build the ISO

GOS is built with Debian's `live-build`. Choose one:

| Your computer | Command |
|---|---|
| Debian 13 | `sudo ./build.sh` |
| Any Linux or macOS with Docker | `./build-in-docker.sh` |
| Windows 10/11 | `powershell -ExecutionPolicy Bypass -File build-windows.ps1` (uses WSL) |
| GitHub | Push the repository: the **Build GOS ISO** workflow produces the ISO as an artifact |

The ISO is written to `out/gos-1.0-amd64.hybrid.iso`. The first build downloads about 2 GB and takes 20–60 minutes.

**Cove:** build its Linux package from source with `sudo packages/build-cove.sh /path/to/GC-browser` (about 5 minutes; the repository is private, so clone it first). build.sh installs `packages/cove-browser_*.deb`. Without it, build.sh falls back to `Cove Setup 1.0.0.exe` in the repository root (or `COVE_URL`), Both files are too large for Git, so `.gitignore` excludes them.

## Try or install it

1. Write the ISO to a USB stick with [balenaEtcher](https://etcher.balena.io/) or Rufus (DD mode). On Linux, use `dd`.
2. Boot the PC from the USB stick. GOS starts as a live system, so you can try it without installing.
3. Double-click **Install GOS** to install it to the disk.

To test it in a virtual machine on Windows, use `run-vm.ps1`, which needs QEMU.

## Repository layout

```
distro/                    live-build configuration (this IS the OS)
  auto/config              distribution, architecture, boot options
  config/package-lists/    every package in GOS
  config/hooks/normal/     build steps: themes, branding, artwork, cleanup
  config/includes.chroot/  files copied into the system
    usr/bin/gos-*          GOS tools: settings, session, spotlight, launchpad, cove
    usr/share/gos/         wallpapers, logo, defaults, rofi themes
apps/                      community apps and the app template
docs/                      architecture and app development guides
experimental/gos-native/   an early from-scratch kernel prototype (not used by the ISO)
```

## Contributing

GOS is a community project, and everyone is welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) to get started. If you want to build apps for GOS, read [docs/APP-DEVELOPMENT.md](docs/APP-DEVELOPMENT.md). Everyone who takes part must follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Licence

GOS's own code and artwork are licensed under the [MIT License](LICENSE). GOS also bundles third-party software under its own licences:
- Debian packages: various free licences
- WhiteSur themes: MIT/GPL
- LibreOffice: MPL-2.0
- Wine: LGPL-2.1
- Inter font: OFL

Cove is © GetConvertor and is distributed under its own terms.

GOS is not affiliated with Apple Inc. "macOS" is a trademark of Apple Inc. GOS uses no Apple artwork, fonts or code.
