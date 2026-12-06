# Building apps for GOS

GOS is based on Debian 13, so **any Linux desktop app is a GOS app**. You can write apps in Python, C, C++, Rust, Vala, JavaScript or any other language with a GTK or Qt binding. This guide explains how to make an app feel at home on GOS and how to publish it in the community catalogue.

## Quick start (5 minutes)

```sh
cp -r apps/hello-gos apps/my-app
cd apps/my-app
# rename hello-gos -> my-app in the files, then try it:
python3 my-app.py
```

[`apps/hello-gos`](../apps/hello-gos) is a complete, minimal GTK 3 app that follows the GOS design guidelines. It comes with a launcher entry and a manifest.

## Toolkits

| Toolkit | Fit with GOS | Notes |
|---|---|---|
| **GTK 3** (recommended) | Perfect | Uses the GOS theme, accent colour and dark mode automatically |
| GTK 4 / libadwaita | Very good | Follows dark mode via `color-scheme`; libadwaita uses its own styling |
| Qt 5/6 | Good | Install `qt5-style-plugins`/`qt6-gtk-platformtheme` for a matching look |
| Electron / web | OK | Heavier on low-end PCs; respect `prefers-color-scheme` |

## Design guidelines

GOS should feel clean, calm and consistent. Your app should:

1. **Use a header bar.** Put the main actions in the title bar (`Gtk.HeaderBar`) instead of a menu bar and toolbar. The window buttons are on the left by default, so keep the left side of the header bar free.
2. **Follow the theme.** Don't hard-code colours. Use theme colours (`@theme_bg_color`, `@theme_selected_bg_color`) so the user's accent colour and dark mode apply.
3. **Spacing:** use an 8 px grid. Window content has 24–28 px margins, and grouped settings sit in rounded cards with a 10–12 px radius.
4. **Typography:** the system font is Inter. Use a bold 20 px title per page and 13 px secondary text with 60 % opacity.
5. **Icons:** use symbolic icons (`*-symbolic`) in header bars, and a full-colour app icon (SVG, 256×256 canvas) for the launcher.
6. **Be light.** Start in under a second on a low-end PC, use under 100 MB of RAM for simple apps, and add no background services unless they're needed.
7. **Respect Low-end mode.** If your app has animations, check `~/.config/gos/settings.json` → `"low_end": true` and turn them off.

## Integrating with GOS

| What | How |
|---|---|
| App appears in Launchpad/Spotlight | Install a `.desktop` file to `/usr/share/applications/` |
| Open files of a type | Add `MimeType=` to the `.desktop` file |
| Notifications | `notify-send` or `Gio.Notification` |
| Read GOS appearance | `~/.config/gos/state.json` → `{"dark": true/false}` |
| Open GOS Settings on a page | `gos-settings --page wallpaper` (pages: appearance, wallpaper, dock, windows, effects, display, apps, keyboard, about) |
| Pin to the dock | Users drag the app onto the dock (Plank) |

## Publishing in the GOS app catalogue

1. Put your app in `apps/<app-id>/` with:
   - `gos-app.json`: the manifest (see below)
   - the source code, a `.desktop` file and an icon
   - a `README.md` that says what the app does, with a screenshot
2. Open a pull request. A maintainer reviews it for the design guidelines, its size and its licence.
3. Accepted apps are packaged and offered in the GOS App Center (planned for GOS 1.1).

### `gos-app.json`

```json
{
  "id": "hello-gos",
  "name": "Hello GOS",
  "version": "1.0.0",
  "summary": "A tiny example app",
  "author": "Your Name",
  "license": "MIT",
  "homepage": "https://example.org",
  "category": "Utility",
  "depends": ["python3-gi", "gir1.2-gtk-3.0"],
  "install": {
    "hello-gos.py": "/usr/bin/hello-gos",
    "hello-gos.desktop": "/usr/share/applications/hello-gos.desktop"
  }
}
```

Apps must be open-source and must not collect personal data without asking. Apps must not contain malware, cryptocurrency miners, ads or trackers.

## Windows apps

Users can run many Windows programs directly with Wine. If you maintain a Windows app, test it with `wine yourapp.exe` on GOS. A native Linux build is always better: it's faster and integrates properly with the desktop.
