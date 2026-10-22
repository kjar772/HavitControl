#!/usr/bin/env bash
set -Eeuo pipefail

if [[ "$EUID" -eq 0 ]]; then
    echo "Uruchom ./uninstall.sh jako zwykły użytkownik, bez sudo."
    exit 1
fi

if ! command -v sudo >/dev/null 2>&1; then
    echo "Brak sudo."
    exit 1
fi

echo "Ten skrypt usunie program i jego usługi systemowe."
echo "Twoje profile w ~/.config/HavitControl pozostaną nietknięte."
read -r -p "Kontynuować? [t/N] " answer
[[ "$answer" == "t" || "$answer" == "T" ]] || exit 0

systemctl --user disable --now havitcontrol-windowtracker.service 2>/dev/null || true
rm -f "$HOME/.config/systemd/user/havitcontrol-windowtracker.service"
systemctl --user daemon-reload 2>/dev/null || true

if command -v kwriteconfig6 >/dev/null 2>&1; then
    kwriteconfig6 --file "$HOME/.config/kwinrc" \
        --group Plugins --key havitcontrol-trackerEnabled false
fi

rm -rf "$HOME/.local/share/kwin/scripts/havitcontrol-tracker"

sudo systemctl disable --now havit-buttons.service 2>/dev/null || true
sudo rm -f /etc/systemd/system/havit-buttons.service
sudo rm -f /etc/havitcontrol/havitcontrol.env
sudo rmdir /etc/havitcontrol 2>/dev/null || true
sudo rm -f /usr/local/sbin/havit-ms814-prepare
sudo rm -f /usr/local/bin/havit-buttons-new.py
sudo rm -f /usr/local/bin/HavitControl
sudo rm -f /usr/local/bin/HavitControlWindowTracker
sudo rm -f /usr/local/share/applications/havitcontrol.desktop
sudo systemctl daemon-reload

if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /KWin reconfigure >/dev/null 2>&1 || true
fi

echo
echo "Odinstalowano HavitControl."
echo "Konfiguracja użytkownika nie została usunięta."
