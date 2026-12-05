#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
USER_NAME="${SUDO_USER:-${USER}}"

if [[ "$EUID" -eq 0 ]]; then
    echo "Uruchom ./install.sh jako zwykły użytkownik, bez sudo."
    exit 1
fi

if ! command -v sudo >/dev/null 2>&1; then
    echo "Brak sudo. Zainstaluj je i uruchom instalator ponownie."
    exit 1
fi

if [[ ! -f /etc/arch-release ]]; then
    echo "Ten instalator jest przeznaczony dla Arch Linux i CachyOS."
    exit 1
fi

if [[ "$XDG_CURRENT_DESKTOP" != *KDE* && "$XDG_SESSION_DESKTOP" != *KDE* ]]; then
    echo "Ostrzeżenie: nie wykryto sesji KDE Plasma. Integracja KWin może nie działać."
fi

if [[ ! -f "$ROOT_DIR/CMakeLists.txt" ||
      ! -f "$ROOT_DIR/src/daemon/havit-buttons.py" ||
      ! -f "$ROOT_DIR/scripts/havit-ms814-prepare" ]]; then
    echo "Brakuje plików projektu. Uruchom instalator z katalogu HavitControl."
    exit 1
fi

USER_HOME="$(getent passwd "$USER_NAME" | cut -d: -f6)"
USER_UID="$(id -u "$USER_NAME")"

if [[ -z "$USER_HOME" || ! -d "$USER_HOME" ]]; then
    echo "Nie udało się ustalić katalogu domowego użytkownika $USER_NAME."
    exit 1
fi

CONFIG_DIR="$USER_HOME/.config/HavitControl/HavitControl"
CONFIG_FILE="$CONFIG_DIR/profiles.json"
RUNTIME_FILE="/run/user/$USER_UID/havitcontrol-active-window"

echo "==> Instalowanie zależności..."
sudo pacman -S --needed cmake base-devel qt6-base libusb pkgconf python-evdev

echo "==> Budowanie HavitControl..."
cmake -S "$ROOT_DIR" -B "$ROOT_DIR/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT_DIR/build" --parallel

for binary in HavitControl HavitControlWindowTracker; do
    if [[ ! -x "$ROOT_DIR/build/$binary" ]]; then
        echo "Nie znaleziono pliku wykonywalnego: build/$binary"
        exit 1
    fi
done

echo "==> Instalowanie plików systemowych..."
sudo install -Dm755 "$ROOT_DIR/build/HavitControl" /usr/local/bin/HavitControl
sudo install -Dm755 "$ROOT_DIR/build/HavitControlWindowTracker" /usr/local/bin/HavitControlWindowTracker
sudo install -Dm755 "$ROOT_DIR/src/daemon/havit-buttons.py" /usr/local/bin/havit-buttons-new.py
sudo install -Dm644 "$ROOT_DIR/src/daemon/havit-device.py" /usr/local/bin/havit-device.py
if [[ -d /usr/share/libratbag ]]; then
    sudo install -Dm644 "$ROOT_DIR/packaging/sinowealth-258a-1007.device" \
        /usr/share/libratbag/sinowealth-258a-1007.device
fi
sudo install -Dm755 "$ROOT_DIR/scripts/havit-ms814-prepare" /usr/local/sbin/havit-ms814-prepare

sudo install -d -m755 /etc/havitcontrol
sudo install -d -m755 /usr/local/share/applications
sudo install -Dm644 "$ROOT_DIR/assets/havitcontrol.svg" \
    /usr/share/icons/hicolor/scalable/apps/havitcontrol.svg

sudo tee /etc/systemd/system/havit-buttons.service >/dev/null <<'UNIT'
[Unit]
Description=HavitControl mouse buttons and macros
After=systemd-udev-settle.service

[Service]
Type=simple
EnvironmentFile=/etc/havitcontrol/havitcontrol.env
ExecStartPre=/usr/local/sbin/havit-ms814-prepare
ExecStart=/usr/bin/python3 /usr/local/bin/havit-buttons-new.py
Restart=on-failure
RestartSec=2

[Install]
WantedBy=multi-user.target
UNIT

# EnvironmentFile is generated with systemd-compatible quoted values.
python3 - "$CONFIG_FILE" "$RUNTIME_FILE" <<'PY' | sudo tee /etc/havitcontrol/havitcontrol.env >/dev/null
import sys

def quote(value):
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'

print("HAVITCONTROL_CONFIG=" + quote(sys.argv[1]))
print("HAVITCONTROL_ACTIVE_WINDOW=" + quote(sys.argv[2]))
PY

sudo tee /usr/local/share/applications/havitcontrol.desktop >/dev/null <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=HavitControl
Comment=Konfiguracja przycisków myszy Havit
Exec=/usr/local/bin/HavitControl
Icon=havitcontrol
Terminal=false
Categories=Settings;HardwareSettings;
DESKTOP

echo "==> Przygotowanie konfiguracji użytkownika..."
mkdir -p "$CONFIG_DIR"
if [[ ! -f "$CONFIG_FILE" ]]; then
    cat > "$CONFIG_FILE" <<'JSON'
{
  "activeProfile": "Domyślny",
  "profiles": [
    {
      "applicationPatterns": [],
      "buttonBindings": {
        "275": {"keyCode": 115, "macroName": "", "type": "key"},
        "276": {"keyCode": 114, "macroName": "", "type": "key"}
      },
      "macros": [],
      "name": "Domyślny"
    }
  ],
  "version": 1
}
JSON
else
    echo "Zachowuję istniejące profile: $CONFIG_FILE"
fi

echo "==> Instalowanie odbiornika aktywnego okna..."
KW_USER_DIR="$USER_HOME/.local/share/kwin/scripts/havitcontrol-tracker"
mkdir -p "$KW_USER_DIR/contents/code"
install -Dm644 "$ROOT_DIR/kwin/havitcontrol-tracker/metadata.json" "$KW_USER_DIR/metadata.json"
install -Dm644 "$ROOT_DIR/kwin/havitcontrol-tracker/contents/code/main.js" "$KW_USER_DIR/contents/code/main.js"

USER_SERVICE_DIR="$USER_HOME/.config/systemd/user"
mkdir -p "$USER_SERVICE_DIR"
cat > "$USER_SERVICE_DIR/havitcontrol-windowtracker.service" <<'UNIT'
[Unit]
Description=HavitControl active window tracker
After=graphical-session.target

[Service]
Type=simple
ExecStart=/usr/local/bin/HavitControlWindowTracker
Restart=on-failure
RestartSec=2

[Install]
WantedBy=default.target
UNIT

# Keep the files owned by the user running the installer.
if [[ "$USER_NAME" == "$USER" ]]; then
    chown -R "$USER_NAME":"$(id -gn "$USER_NAME")" \
        "$USER_HOME/.local/share/kwin/scripts/havitcontrol-tracker" \
        "$USER_SERVICE_DIR" "$CONFIG_DIR"
fi

if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file "$USER_HOME/.config/kwinrc" \
        --group Plugins --key havitcontrol-trackerEnabled true
fi

if command -v systemctl >/dev/null 2>&1; then
    systemctl --user daemon-reload
    systemctl --user enable havitcontrol-windowtracker.service
    systemctl --user restart havitcontrol-windowtracker.service
fi

sudo systemctl daemon-reload
if systemctl list-unit-files ratbagd.service >/dev/null 2>&1; then
    sudo systemctl enable --now ratbagd.service || \
        echo "UWAGA: ratbagd nie wystartował; DPI może wymagać uruchomienia go ręcznie."
fi
sudo systemctl enable havit-buttons.service
if ! sudo systemctl restart havit-buttons.service; then
    echo "UWAGA: usługa przycisków nie wystartowała. Sprawdź podłączenie myszy i logi."
fi

if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /KWin reconfigure >/dev/null 2>&1 || true
fi

echo
echo "Instalacja zakończona."
echo "Uruchom HavitControl z menu aplikacji."
echo "Konfiguracja: $CONFIG_FILE"
echo "Jeśli śledzenie aktywnego okna nie działa, wyloguj się i zaloguj ponownie do KDE."
if [[ ! -e /dev/input/by-id/usb-SINOWEALTH_Wired_Gaming_Mouse-if01-hidraw ]]; then
    echo "UWAGA: nie wykryto myszy. Podłącz ją i sprawdź: systemctl status havit-buttons.service"
fi
