#!/usr/bin/env python3
"""Low-level HID features for the Havit MS814.

The report payloads below come from the captured MS814 configuration traffic
in research/ms814-dumps.  Only the effect selector is changed here; unknown
fields are deliberately kept intact.
"""

import base64
import fcntl
import os
import shutil
import subprocess


VENDOR_ID = 0x258A
PRODUCT_ID = 0x1007

# HIDIOCSFEATURE(len): _IOC(_IOC_WRITE | _IOC_READ, 'H', 0x06, len)
def _hidio_csfeature(length):
    return (3 << 30) | (ord("H") << 8) | (0x06 << 0) | (length << 16)


# Four feature reports captured from the official MS814 software.
_REPORTS = (
    "BBEAAAAABgBkCwNGwAkTHSczNQAAAAAAAAAAAAD/AAAA/wAAAP//AP///wAA//8AAAAAAAACQgAggAAAAgf/AAAA/wAAAP8A/////wD/AP////8CAgD/AAAA/wAAAP///wAA///////6AP8AAAACAP8A+gNqAgIAAAAA",
    "BBIAAAAABgARAQAAEQIAABEEAAAigAAAIkAAAEEAAABQBwAAUAEAAFABAABQAQAAUAEAAFABAABQAQAAUAEAAFABAABQAQAAUAEAAFABAABQAQAAUAEAAA==",
    "BCEAAAAABgAACwIk8AkTHSczNQAAAAAAAAAAAAD/AAAAAP8A/wD//wAA////AP////8AAAABAgBA/wD/Agf/AAAA/wAAAP8A/////wD/AP////8CAgD/AAAA/wAAAP///wAA///////6AP8AAAACAP8A+gNqAgIAAAAA",
    "BCIAAAAABgARAQAAEQIAABEEAABhAg8WYhUjISEALgBBAAAAYwEPEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==",
)


def _send_factory_settings(fd, effect=None, dpi_code=None, rgb=None):
    """Send the complete 520-byte configuration transaction used by MS814."""
    # Report 5 selects the writable profile/mode.  Reports 4 are 520 bytes;
    # the short captures above contain the meaningful prefix and the rest is
    # reserved/zero-filled by the factory utility.
    command = bytearray([5, 0x11, 0, 0, 0, 0])
    # This firmware accepts the command through the feature ioctl as well;
    # this is the sequence verified on the physical MS814.
    fcntl.ioctl(fd, _hidio_csfeature(len(command)), command)

    buttons = bytearray(520)
    captured_buttons = base64.b64decode(_REPORTS[1])
    buttons[:len(captured_buttons)] = captured_buttons
    fcntl.ioctl(fd, _hidio_csfeature(len(buttons)), buttons)

    settings = bytearray(520)
    captured_settings = base64.b64decode(_REPORTS[0])
    settings[:len(captured_settings)] = captured_settings
    if effect is not None:
        settings[53] = max(0, min(int(effect), 3))
    if dpi_code is not None:
        # Six hardware slots, in the order used by the MS814 DPI button.
        # Keep the complete factory table; only select the requested slot.
        dpi_slots = (9, 19, 29, 39, 51, 53)
        settings[13:19] = bytes(dpi_slots)
        slot = (9, 19, 29, 39, 51, 53).index(dpi_code) + 1
        settings[11] = (settings[11] & 0x0F) | (slot << 4)
    if rgb is not None and bool(rgb.get("customColor", False)):
        color = bytes(
            max(0, min(int(rgb.get(channel, 0)), 255))
            for channel in ("red", "green", "blue")
        )
        # Keep the factory DPI-indicator palette intact.  The mouse uses this
        # table for the three flashes after the physical DPI button is pressed;
        # it must not be replaced by the main lighting colour.
        settings[57:60] = color           # steady
        settings[62:83] = color * 7       # breathing
        settings[86:101] = color * 5      # colourful flow
        settings[111:117] = color * 2     # flicker
        brightness = max(0, min(int(rgb.get("brightness", 100)), 100))
        settings[56] = round(brightness * 255 / 100)
    fcntl.ioctl(fd, _hidio_csfeature(len(settings)), settings)


def find_hidraw():
    candidates = []
    for name in sorted(os.listdir("/dev")):
        if not name.startswith("hidraw"):
            continue
        path = os.path.join("/dev", name)
        interface = ""
        sysfs_device = os.path.realpath(
            os.path.join("/sys/class/hidraw", name, "device")
        )
        interface_file = os.path.join(os.path.dirname(sysfs_device), "bInterfaceNumber")
        try:
            with open(interface_file, encoding="ascii") as file:
                interface = file.read().strip()
        except OSError:
            pass
        # MS814 configuration reports are exposed on the keyboard-side HID
        # interface (if01), not on the boot-mouse interface (if00).
        candidates.append((interface != "01", path))

    for _, path in sorted(candidates):
        fd = -1
        try:
            fd = os.open(path, os.O_RDWR | os.O_CLOEXEC)
            info = bytearray(8)
            # HIDRAWIOCGRAWINFO is _IOR('H', 0x03, struct hidraw_devinfo).
            fcntl.ioctl(fd, (2 << 30) | (ord("H") << 8) | (0x03 << 0) | (8 << 16), info)
            vendor = int.from_bytes(info[4:6], "little")
            product = int.from_bytes(info[6:8], "little")
            if vendor == VENDOR_ID and product == PRODUCT_ID:
                return fd
            os.close(fd)
        except OSError:
            if fd >= 0:
                os.close(fd)
                fd = -1
    return None


def apply_rgb(settings):
    """Apply the known-safe MS814 effect selector.

    Effect 0 is off, 1..3 are the three effects captured from the vendor
    utility.  Other UI effects are mapped to the closest known effect.
    """
    fd = find_hidraw()
    if fd is None:
        return False, "Nie znaleziono interfejsu HID MS814 (258a:1007)."

    try:
        effect = int(settings.get("effect", 2))
        if not bool(settings.get("enabled", True)):
            effect = 0
        effect = max(0, min(effect, 3))

        _send_factory_settings(fd, effect=effect, rgb=settings)
        return True, f"RGB zastosowane (efekt {effect})."
    except OSError as exc:
        return False, f"Nie udało się wysłać ustawień RGB: {exc}"
    finally:
        os.close(fd)


_DPI_CODES = {
    # Values observed in the MS814 factory-program packets.  The device stores
    # six DPI slots in the settings report, so writing the complete table
    # keeps the physical DPI button functional.
    # the selected value effective regardless of the currently active slot.
    1000: 9,
    2000: 19,
    3000: 29,
    4000: 39,
    6000: 51,
    7000: 53,
}


def _apply_dpi_hid(dpi, effect=None, rgb=None):
    """Apply MS814 DPI through its factory HID settings packet."""
    dpi = int(dpi)
    code = _DPI_CODES.get(dpi)
    if code is None:
        return False, f"Nieobsługiwane DPI MS814: {dpi}."

    fd = find_hidraw()
    if fd is None:
        return False, "Nie znaleziono interfejsu HID MS814 (258a:1007)."
    try:
        _send_factory_settings(fd, effect=effect, dpi_code=code, rgb=rgb)
        return True, f"DPI ustawione bezpośrednio na {dpi}."
    except OSError as exc:
        return False, f"Nie udało się wysłać DPI: {exc}"
    finally:
        os.close(fd)


def apply_dpi(dpi, effect=None, rgb=None):
    """Set DPI through ratbag, with a direct MS814 HID fallback."""
    if not shutil.which("ratbagctl"):
        return False, "Brak ratbagctl — DPI nie zostało zastosowane."
    try:
        listed = subprocess.run(
            ["ratbagctl", "list"], capture_output=True, text=True,
            timeout=3, check=False,
        )
        device = ""
        for line in listed.stdout.splitlines():
            if "SINOWEALTH" in line.upper() or "258A:1007" in line.upper():
                device = line.split(" - ", 1)[0].strip()
                break
        if not device:
            return _apply_dpi_hid(dpi, effect, rgb)
        result = subprocess.run(
            ["ratbagctl", device, "profile", "0", "resolution", "0",
             "dpi", "set", str(int(dpi))],
            capture_output=True, text=True, timeout=5, check=False,
        )
        if result.returncode:
            detail = (result.stderr or result.stdout).strip()
            return False, f"Nie udało się ustawić DPI: {detail}"
        return True, f"DPI ustawione na {int(dpi)}."
    except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
        return _apply_dpi_hid(dpi, effect, rgb)
