# HavitControl

HavitControl to narzędzie Qt6 dla Linuksa do przypisywania funkcji bocznym
przyciskom myszy Havit MS814 (identyfikator USB `258a:1007`).

## Funkcje

- Przypisywanie klawiszy do przycisków bocznych.
- Makra klawiaturowe.
- Profile z automatycznym przełączaniem na podstawie aktywnego okna.
  W polu „Tylko dla aplikacji” wpisz np. `cs2` albo `discord`; profil z
  wpisanym wzorcem będzie używany wyłącznie dla pasującej aplikacji. Profil
  bez wzorca pozostaje domyślny poza przypisanymi aplikacjami.
- Integracja z KDE Plasma/KWin.
- Wybór DPI sprzętowego przez bezpośredni protokół HID MS814 (z opcjonalną
  próbą użycia `libratbag`).
- Stosowanie efektu RGB przez raporty HID MS814.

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

Instalator uruchamia również `ratbagd`, ale MS814 nie jest obecnie wystawiany
przez sterownik Sinowealth w każdej wersji `libratbag`. HavitControl ma więc
bezpośredni fallback HID dla DPI. Jeśli DPI nie reaguje, sprawdź:

```sh
systemctl status ratbagd.service
ratbagctl list
```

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
- Wysyłanie koloru/jasności/szybkości RGB wymaga dalszego mapowania pól raportu;
  obecny backend obsługuje wybór efektu, jasność oraz paletę domyślną lub własny
  kolor. Obsługa zależy od firmware myszy.

## Licencja

Projekt jest udostępniony na licencji MIT. Szczegóły znajdują się w pliku
`LICENSE`.

## Publikacja i rozwój

HavitControl jest projektem społecznościowym. Backend korzysta z protokołu HID
myszy MS814; nie dołączamy binarnego oprogramowania fabrycznego myszy.
