# HavitControl

HavitControl is an open-source Linux control panel and background service for
the Havit MS814 / SINOWEALTH mouse (`USB 258a:1007`). It configures side
buttons, keyboard macros, hardware DPI, and RGB lighting profiles.

The project is intended for Linux. Windows users can use the manufacturer's
official software.

## Features

- Side-button remapping to keyboard keys or macros.
- Keyboard macros with configurable delays.
- Six hardware DPI levels: 1000, 2000, 3000, 4000, 6000, and 7000 DPI.
- Per-profile polling rate: 125, 250, 500, or 1000 Hz.
- RGB effects, brightness, and custom or factory colour palettes.
- Separate profiles for games and applications.
- Automatic profile switching from the active window on KDE Plasma/KWin.
- Direct HID fallback for DPI and RGB when `ratbagd` does not recognise MS814.
- Dark Qt6 interface and an installable system service.

## Compatibility

| System | Installation | Automatic application profiles |
| --- | --- | --- |
| Arch Linux / CachyOS | Supported by `install.sh` | KDE Plasma/KWin |
| Debian / Ubuntu | Supported by `install.sh` | KDE Plasma/KWin |
| Fedora | Supported by `install.sh` | KDE Plasma/KWin |
| openSUSE | Supported by `install.sh` | KDE Plasma/KWin |
| Other systemd Linux | Manual dependencies may be needed | KDE/KWin only, unless adapted |
| Windows | Not supported by this project | Use the official Havit software |

Basic button, DPI, and RGB control does not require KDE. The automatic active
window integration currently uses a KWin script, so other desktop environments
can use the default profile but need a separate active-window integration for
automatic application profiles. The installer requires systemd, udev, sudo,
and a supported package manager.

## Requirements

- Linux with systemd and udev.
- Python 3 and `python3-evdev`.
- Qt6 Widgets and DBus.
- CMake, a C++17 compiler, libusb, and pkg-config.
- A connected Havit MS814 / SINOWEALTH `258a:1007` mouse.
- sudo access for installing packages and system services.

## Installation

Clone the repository and run the installer as a normal user. Do not put
`sudo` before `./install.sh` — the script asks for sudo only when needed:

```sh
git clone https://github.com/kjar772/HavitControl.git
cd HavitControl
./install.sh
```

The installer detects `pacman`, `apt`, `dnf`, or `zypper`, installs the needed
dependencies, builds the Qt application, installs the HID daemon and services,
and preserves an existing configuration at:

```text
~/.config/HavitControl/HavitControl/profiles.json
```

After installation, start **HavitControl** from the application menu. If the
mouse was connected during installation, the service should already be active.
If not, reconnect the mouse and run:

```sh
sudo systemctl restart havit-buttons.service
```

On KDE Plasma, enable the KWin integration if needed and log out/in once after
installation. On other desktops, the main application and default profile can
still be used without the KWin tracker.

## Setting up application profiles

1. Create or select a profile, for example `CS2`.
2. In **Tylko dla aplikacji**, enter an identifying fragment such as `cs2`.
3. Configure its buttons, DPI, and RGB settings.
4. Create another profile, for example `Discord`, and enter `discord` there.
5. Leave the application field empty on one profile to make it the default.

Application names are matched against the KWin resource class and window
title, without case sensitivity. Multiple entries can be separated by commas,
for example `cs2, counter-strike`. A profile with an application pattern is
used only when that application matches; it is not used as the fallback
profile outside that application.

## Services and diagnostics

Button/DPI/RGB daemon:

```sh
systemctl status havit-buttons.service --no-pager
journalctl -u havit-buttons.service -b --no-pager
```

KDE active-window tracker:

```sh
systemctl --user status havitcontrol-windowtracker.service --no-pager
journalctl --user -u havitcontrol-windowtracker.service -b --no-pager
```

Check that the mouse is visible to Linux:

```sh
lsusb -d 258a:1007
ls -l /dev/input/by-id/*SINOWEALTH* 2>/dev/null
```

`ratbagctl list` may show no device. That is expected on systems where
`libratbag` has no Sinowealth device definition; HavitControl then uses its
direct HID protocol for DPI and RGB.

If the service cannot find the mouse, reconnect it and run:

```sh
sudo systemctl restart havit-buttons.service
journalctl -u havit-buttons.service -b -n 40 --no-pager
```

## Updating

From the project directory:

```sh
git pull --ff-only
./install.sh
sudo systemctl restart havit-buttons.service
```

Existing profiles are preserved by the installer.

## Uninstallation

```sh
./uninstall.sh
```

The script removes the application, services, and KDE tracker, but keeps the
user profile file. Delete the configuration manually only if you really want
to reset all profiles:

```sh
rm -rf ~/.config/HavitControl
```

## Development

Build without installing:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The HID implementation is specific to the MS814 firmware and USB ID
`258a:1007`; other mice require a separate protocol implementation.

## License

MIT. See [LICENSE](LICENSE).
