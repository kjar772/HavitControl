# HavitControl

HavitControl to narzędzie Qt6 dla Linuksa do przypisywania funkcji bocznym
przyciskom myszy Havit MS814 (identyfikator USB `258a:1007`).

## Funkcje

- Przypisywanie klawiszy do przycisków bocznych.
- Makra klawiaturowe.
- Profile z automatycznym przełączaniem na podstawie aktywnego okna.
- Integracja z KDE Plasma/KWin.

## Wymagania

- Arch Linux lub CachyOS.
- KDE Plasma z KWin.
- Mysz zgodna z `SINOWEALTH 258a:1007`.
- Połączenie z internetem i uprawnienia `sudo` do instalacji pakietów i usług.

## Instalacja

Uruchom w katalogu projektu, jako zwykły użytkownik — **nie używaj `sudo` przed
skryptem**:

```sh
./install.sh
```

Instalator buduje program, instaluje wymagane pakiety, konfiguruje usługę
obsługującą przyciski oraz usługę śledzącą aktywne okno.

Po instalacji uruchom HavitControl z menu aplikacji. Przy pierwszej instalacji
powstanie domyślny profil. Istniejące profile nie są nadpisywane.

Jeśli integracja KWin nie zadziała od razu, wyloguj się z KDE i zaloguj ponownie.

## Przydatne polecenia

```sh
systemctl status havit-buttons.service
journalctl -u havit-buttons.service -b
systemctl --user status havitcontrol-windowtracker.service
journalctl --user -u havitcontrol-windowtracker.service -b
```

## Odinstalowanie

```sh
./uninstall.sh
```

Skrypt usuwa program, usługi i skrypt KWin, ale **nie usuwa konfiguracji
użytkownika** z `~/.config/HavitControl/`.

## Uwagi

- Instalator jest przeznaczony dla Arch Linux/CachyOS i KDE Plasma.
- Nie usuwa Input Remapper ani innych narzędzi.
- W przypadku innej myszy trzeba dostosować identyfikator USB i obsługę raportów HID.
