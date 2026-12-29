#!/usr/bin/env python3

import json
import os
import sys
import time
import threading
import queue
import importlib.util
import select
import glob

from evdev import UInput, ecodes as e

_device_spec = importlib.util.spec_from_file_location(
    "havit_device",
    os.path.join(os.path.dirname(__file__), "havit-device.py"),
)
_device = importlib.util.module_from_spec(_device_spec)
_device_spec.loader.exec_module(_device)

DEVICE = os.environ.get("HAVITCONTROL_DEVICE", "")

CONFIG = os.environ.get(
    "HAVITCONTROL_CONFIG",
    os.path.expanduser(
        "~/.config/HavitControl/HavitControl/profiles.json"
    ),
)

ACTIVE_WINDOW = os.environ.get(
    "HAVITCONTROL_ACTIVE_WINDOW",
    os.path.join(
        os.environ.get("XDG_RUNTIME_DIR", f"/run/user/{os.getuid()}"),
        "havitcontrol-active-window",
    ),
)

BUTTONS = {
    0x40: "275",
    0x80: "276",
}


def load_profile():
    with open(CONFIG, "r", encoding="utf-8") as file:
        root = json.load(file)

    profiles = root.get("profiles", [])
    active_name = root.get("activeProfile", "")

    # Profil bez przypisanej aplikacji jest profilem domyślnym.
    active_profile = next(
        (p for p in profiles if p.get("name") == active_name),
        None,
    )

    try:
        with open(ACTIVE_WINDOW, encoding="utf-8") as f:
            lines = f.read().splitlines()
        window_text = " ".join(lines[:2]).casefold()
    except OSError:
        window_text = ""

    matched_profile = None
    for candidate in profiles:
        patterns = candidate.get("applicationPatterns", [])
        if not isinstance(patterns, list):
            continue
        if any(
            isinstance(x, str) and x.strip()
            and x.strip().casefold() in window_text
            for x in patterns
        ):
            matched_profile = candidate
            break

    if matched_profile is not None:
        profile = matched_profile
    elif active_profile is not None and not active_profile.get(
            "applicationPatterns", []):
        profile = active_profile
    else:
        # A profile assigned to an application must not become the fallback
        # outside that application. Prefer an unassigned profile instead.
        profile = next(
            (p for p in profiles if not p.get("applicationPatterns", [])),
            active_profile,
        )

    if profile is None:
        raise ValueError(
            f"Nie znaleziono aktywnego profilu: {active_name!r}"
        )

    bindings = {}
    for button, binding in profile.get("buttonBindings", {}).items():
        if not isinstance(binding, dict):
            continue

        kind = binding.get("type", "none")

        if kind == "key":
            code = binding.get("keyCode", 0)
            if isinstance(code, int) and 1 <= code <= e.KEY_MAX:
                bindings[str(button)] = ("key", code)

        elif kind == "macro":
            name = binding.get("macroName", "")
            if isinstance(name, str) and name:
                bindings[str(button)] = ("macro", name)

    macros = {}
    for macro in profile.get("macros", []):
        if not isinstance(macro, dict):
            continue

        name = macro.get("name")
        events = macro.get("events", [])

        if not isinstance(name, str) or not isinstance(events, list):
            continue

        valid_events = []
        for event in events:
            if not isinstance(event, dict):
                continue

            code = event.get("keyCode", 0)
            pressed = event.get("pressed", True)
            delay = event.get("delayMs", 0)

            if not isinstance(code, int) or not 1 <= code <= e.KEY_MAX:
                continue
            if not isinstance(pressed, bool):
                continue
            if not isinstance(delay, int):
                delay = 0

            valid_events.append({
                "keyCode": code,
                "pressed": pressed,
                "delayMs": max(0, min(delay, 60000)),
            })

        macros[name] = valid_events

    return (bindings, macros, profile.get("rgb", {}),
            profile.get("dpi", 1000), profile.get("pollingRate", 500))


def find_button_device():
    """Find the MS814 keyboard-side HID interface across udev naming styles."""
    candidates = []
    if DEVICE:
        candidates.append(DEVICE)
    candidates.extend(glob.glob(
        "/dev/input/by-id/usb-SINOWEALTH*if01-hidraw"
    ))
    candidates.extend(glob.glob("/dev/input/by-id/*258A*if01-hidraw"))

    for candidate in candidates:
        if os.path.exists(candidate):
            return candidate
    return ""


def apply_hardware(rgb, dpi, polling_rate):
    """Apply RGB and DPI in one HID transaction when possible.

    Sending RGB first and DPI immediately afterwards briefly restores the
    factory-selected DPI from the captured packet.  During profile changes
    that intermediate value is visible as a DPI jump.  The direct MS814
    fallback accepts both values in one packet, so use it as the single write.
    """
    dpi_ok, dpi_message = _device.apply_dpi(
        dpi, rgb.get("effect", 2), rgb, polling_rate
    )
    print(f"HavitControl: {dpi_message}", file=sys.stderr, flush=True)

    # If DPI could not be applied, still try to keep RGB usable.  Normally
    # the direct MS814 path above applies both settings together.
    if not dpi_ok:
        rgb_ok, rgb_message = _device.apply_rgb(rgb)
        print(f"HavitControl: {rgb_message}", file=sys.stderr, flush=True)


def main():
    device = find_button_device()
    if not device:
        raise FileNotFoundError(
            "Nie znaleziono interfejsu HID myszy SINOWEALTH 258a:1007"
        )

    bindings, macros, rgb, dpi, polling_rate = load_profile()
    config_mtime = os.stat(CONFIG).st_mtime_ns
    try:
        window_mtime = os.stat(ACTIVE_WINDOW).st_mtime_ns
    except OSError:
        window_mtime = None

    capabilities = {
        e.EV_KEY: list(range(1, e.KEY_MAX + 1))
    }

    ui = UInput(
        capabilities,
        name="HavitControl Virtual Keyboard",
    )

    fd = os.open(device, os.O_RDWR)

    apply_hardware(rgb, dpi, polling_rate)

    # Owners let physical buttons and macros share a key safely.
    lock = threading.RLock()
    active_keys = {}
    macro_queue = queue.Queue()
    stop_token = object()
    macro_counter = 0

    def set_key(owner, code, pressed):
        with lock:
            owners = active_keys.setdefault(code, set())
            was_down = bool(owners)

            if pressed:
                owners.add(owner)
            else:
                owners.discard(owner)

            is_down = bool(owners)

            if was_down != is_down:
                ui.write(e.EV_KEY, code, 1 if is_down else 0)
                ui.syn()

            if not owners:
                active_keys.pop(code, None)

    def release_owner(owner):
        with lock:
            for code in list(active_keys):
                owners = active_keys[code]
                if owner in owners:
                    owners.remove(owner)

                    if not owners:
                        ui.write(e.EV_KEY, code, 0)
                        ui.syn()
                        del active_keys[code]

    def macro_worker():
        while True:
            task = macro_queue.get()

            try:
                if task is stop_token:
                    return

                owner, events = task

                for event in events:
                    if stop_event.is_set():
                        break

                    delay = event["delayMs"] / 1000.0
                    if stop_event.wait(delay):
                        break

                    set_key(
                        owner,
                        event["keyCode"],
                        event["pressed"],
                    )

                # Prevent keys remaining held after a macro.
                release_owner(owner)

            except Exception as exc:
                print(
                    f"HavitControl: błąd makra: {exc}",
                    file=sys.stderr,
                    flush=True,
                )
            finally:
                if task is not stop_token:
                    release_owner(task[0])
                macro_queue.task_done()

    stop_event = threading.Event()
    worker = threading.Thread(
        target=macro_worker,
        name="HavitControl-Macros",
        daemon=True,
    )
    worker.start()

    previous = 0
    held_keys = {}

    print("HavitControl: silnik przycisków i makr aktywny.", flush=True)

    try:
        while True:
            ready, _, _ = select.select([fd], [], [], 0.5)
            data = os.read(fd, 64) if ready else b""

            try:
                mtime = os.stat(CONFIG).st_mtime_ns
                try:
                    new_window_mtime = os.stat(ACTIVE_WINDOW).st_mtime_ns
                except OSError:
                    new_window_mtime = None

                if (mtime != config_mtime
                        or new_window_mtime != window_mtime):
                    (new_bindings, new_macros, new_rgb, new_dpi,
                     new_polling_rate) = load_profile()
                    hardware_changed = (new_rgb != rgb or new_dpi != dpi or
                                        new_polling_rate != polling_rate)
                    bindings = new_bindings
                    macros = new_macros
                    rgb = new_rgb
                    dpi = new_dpi
                    polling_rate = new_polling_rate
                    if hardware_changed:
                        apply_hardware(rgb, dpi, polling_rate)
                    config_mtime = mtime
                    window_mtime = new_window_mtime
                    print(
                        "HavitControl: przeładowano profil.",
                        flush=True,
                    )
            except (OSError, ValueError, json.JSONDecodeError) as exc:
                print(
                        f"HavitControl: błąd konfiguracji: {exc}",
                    file=sys.stderr,
                    flush=True,
                )

            if len(data) < 2 or data[0] != 0x02:
                continue

            buttons = data[1] & 0xC0

            for mask, button_id in BUTTONS.items():
                was_pressed = bool(previous & mask)
                is_pressed = bool(buttons & mask)

                if is_pressed and not was_pressed:
                    binding = bindings.get(button_id)

                    if binding is None:
                        continue

                    kind, value = binding

                    if kind == "key":
                        owner = ("button", mask)
                        set_key(owner, value, True)
                        held_keys[mask] = (owner, value)

                    elif kind == "macro":
                        events = macros.get(value)

                        if events:
                            macro_counter += 1
                            owner = ("macro", macro_counter)
                            macro_queue.put((owner, list(events)))
                            print(
                                f"HavitControl: uruchomiono makro {value!r}.",
                                flush=True,
                            )
                        else:
                            print(
                                f"HavitControl: makro {value!r} "
                                "nie istnieje lub nie ma zdarzeń.",
                                flush=True,
                            )

                elif was_pressed and not is_pressed:
                    held = held_keys.pop(mask, None)

                    if held is not None:
                        owner, code = held
                        set_key(owner, code, False)

            previous = buttons

    finally:
        stop_event.set()
        macro_queue.put(stop_token)

        for mask, (owner, code) in list(held_keys.items()):
            set_key(owner, code, False)

        # Release any keys still held by a macro.
        with lock:
            for code in list(active_keys):
                ui.write(e.EV_KEY, code, 0)
            if active_keys:
                ui.syn()
            active_keys.clear()

        os.close(fd)
        ui.close()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except Exception as exc:
        print(
            f"HavitControl: błąd uruchomienia: {exc}",
            file=sys.stderr,
        )
        sys.exit(1)
