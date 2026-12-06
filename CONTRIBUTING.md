# Contributing to GOS

Thank you for helping build GOS! You don't have to be an expert. Bug reports, translations, wallpapers, documentation and apps are all welcome.

## Ways to help

- **Report bugs.** Open an issue using the *Bug report* template. Include your PC model and what you expected to happen.
- **Suggest features.** Use the *Feature request* template.
- **Build apps.** See [docs/APP-DEVELOPMENT.md](docs/APP-DEVELOPMENT.md) and the template in [apps/hello-gos](apps/hello-gos).
- **Design.** Wallpapers go in `distro/config/includes.chroot/usr/share/gos/wallpapers/` as SVG at 2560×1600. Light/dark pairs are named `name-light.svg` and `name-dark.svg`. Only submit your own work or openly licensed art.
- **Test hardware.** Boot the live ISO on your PC and report what works in the *Hardware report* issue.

## Making a change

1. Fork the repository and create a branch, for example `fix-dock-size`.
2. Make your change. Keep it focused on one thing.
3. Check it:
   - shell scripts: `bash -n file`
   - Python: `python3 -m py_compile distro/config/includes.chroot/usr/bin/gos-settings`
   - the full OS: `sudo ./build.sh`, then boot `out/*.iso` in a VM
4. Open a pull request. Describe what changed and how you tested it, and add screenshots for anything visual.

The **Build GOS ISO** workflow checks every pull request.

## Project principles

1. **Light first.** Every feature must keep GOS usable on a 2 GB RAM PC. Heavy effects must respect *Low-end mode*.
2. **Clean and consistent.** Follow the design guidelines in [docs/APP-DEVELOPMENT.md](docs/APP-DEVELOPMENT.md#design-guidelines).
3. **Customisable, with good defaults.** New options belong in GOS Settings, and the default must look good without any changes.
4. **Original and legal.** Never add Apple or other proprietary artwork, fonts or code.

## Code style

- Shell: POSIX `sh` for scripts that run inside GOS, `bash` for build scripts. Quote variables.
- Python: PEP 8, standard library and PyGObject only. Never crash the desktop: catch errors from external commands.
- Commit messages: imperative mood, for example "Add dock autohide option".

## Licensing

By contributing, you agree that your contribution is licensed under the MIT License.
