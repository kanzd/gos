# GOS architecture

```
┌────────────────────────────────────────────────────────────────┐
│ Apps: Cove · LibreOffice · Files · Terminal · your app         │
├────────────────────────────────────────────────────────────────┤
│ GOS shell                                                      │
│  menu bar ── xfce4-panel (top, translucent)                    │
│  dock ────── Plank (magnification)  [fallback: xfce4-panel]    │
│  windows ─── xfwm4 (WhiteSur theme, buttons on the left)       │
│  effects ─── picom (blur, rounded corners, shadows, animations)│
│  search ──── rofi (Spotlight, Launchpad)                       │
│  settings ── gos-settings (Python/GTK3)                        │
├────────────────────────────────────────────────────────────────┤
│ Services: NetworkManager · PipeWire · BlueZ · udisks · polkit  │
├────────────────────────────────────────────────────────────────┤
│ Debian 13 base · systemd · Linux kernel · firmware             │
└────────────────────────────────────────────────────────────────┘
```

## Login flow

1. LightDM shows the greeter: slick-greeter, with the GOS wallpaper.
2. The XFCE session starts, and `/etc/xdg/autostart/gos-session.desktop` runs `gos-session`.
3. `gos-session` runs `gos-settings --apply`. That reads `~/.config/gos/settings.json`, falling back to defaults, and:
   - detects low-end hardware on first login (RAM < 3 GB, or software rendering)
   - sets the GTK, window and icon themes for Light/Dark and the accent colour
   - sets the wallpaper (the light or dark variant)
   - writes `~/.config/gos/picom.conf` and starts picom, or uses no compositor in Low-end mode
   - configures the menu bar, dock, window buttons, fonts and default browser
4. Plank starts, and the lock screen and power settings are applied.

## Where things come from

| Piece | Source |
|---|---|
| Package selection | `distro/config/package-lists/gos.list.chroot` |
| Optional packages + 32-bit Wine | `hooks/normal/0100-*` |
| WhiteSur GTK/icon/cursor themes | `hooks/normal/0200-*` (cloned at build time) |
| Defaults, artwork, branding, installer | `hooks/normal/0300-*` + `includes.chroot/usr/share/gos/` |
| Installer: boot loader step, packages on the ISO | `hooks/normal/0360-*`, `hooks/normal/0960-*` (see Installer) |
| Size cleanup | `hooks/normal/0900-*` |

## Installer

GOS uses Calamares with Debian's settings (`calamares-settings-debian`) and GOS branding. The installer copies the live system to the disk, then installs GRUB into it with apt. GOS changes three things:

- **Tools in the live system:** `squashfs-tools`, `dosfstools`, `mtools`, `btrfs-progs`, `ntfs-3g` and `cryptsetup` are in `gos.list.chroot`. Calamares needs them to unpack the system, format the EFI partition, shrink a Windows partition for dual boot, and set up encrypted disks.
- **Packages on the medium:** `hooks/normal/0960-gos-installer-pool.hook.binary` puts GRUB (BIOS and UEFI), the signed shim and GRUB, efibootmgr and the LUKS packages, with their dependencies, in `pool/` and `dists/trixie` on the ISO. The installer's `sources-media` step makes the medium an apt source, so installing needs no internet. live-build's own `*.list.binary` mechanism can't download anything with `--build-with-chroot false`, which is why GOS uses the hook instead.
- **Secure Boot:** `hooks/normal/0360-gos-installer.hook.chroot` replaces Debian's boot loader step with `usr/share/gos/defaults/calamares-bootloader-config`, using a dpkg diversion. On UEFI PCs it also installs `shim-signed` and `grub-efi-amd64-signed`, so the installed system starts with Secure Boot on.

The installer's own password rules are relaxed in `defaults/calamares-users.conf`: only a non-empty password is required, and "Require strong passwords" is available as an option.

## Cove

GOS installs Cove's own Linux package, built from Cove's source:

1. `sudo packages/build-cove.sh [SOURCE]` builds it. SOURCE is a checkout of the Cove repository or its git URL; the repository is private, so pass a local clone if git on the build machine has no access. The script runs `npm ci` and `electron-builder --linux deb --x64`, the same as Cove's CI. It uses castLabs' Electron with Widevine and Cove's own `scripts/after-pack.js`. The result is `packages/cove-browser_<version>_amd64.deb`, installed in `/opt/Cove`.
2. `build.sh` copies `packages/*.deb` into `config/packages.chroot`, and live-build installs the package.
3. `hooks/normal/0350-gos-cove.hook.chroot` records the binary in `/opt/gos/cove/bin` (mode `deb`). It gives GOS's `cove.desktop` the package's icon and window class, and diverts the package's own `.desktop` file (`dpkg-divert`) so the Dock shows only one Cove.
4. `gos-cove` starts Cove and logs to `~/.cache/gos/cove.log`. If Cove exits with an error within 8 seconds, it opens Firefox ESR instead.

Without the .deb, build.sh falls back to the Windows installer (`Cove Setup 1.0.0.exe` in the repository root, or `COVE_URL`). The hook then runs Cove's `app.asar` on the Linux build of Electron 45.2.1, which build.sh downloads and checks against its SHA-256 sum (`/opt/gos/cove/native`). If that is unavailable too, it falls back to Wine (`/opt/gos/cove/app`).

