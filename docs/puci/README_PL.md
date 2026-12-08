# PUCI'S BRUCE – OLED + WEBUI EDITION

Bruce (gałąź `dev`) dla **ESP32-S3 N16R8** z wyświetlaczem **SH1106 128×64 I2C**, czterema przyciskami
i sterowaniem z przeglądarki przez **WebSocket**. Wszystkie trzy sposoby obsługi korzystają z **jednego**
systemu nawigacji Bruce (`loopOptions`).

## 1. Co wynika z analizy dostarczonego BIN-a
| Cecha | Wynik |
|---|---|
| Plik | `Bruce-esp32-s3-devkitc-1-psram.bin`, 4 143 360 B – **zmergowany obraz** do wgrania pod adres `0x0` |
| Zawartość | bootloader (0x0) + tablica partycji (0x8000) + aplikacja `factory` (0x10000, rozmiar partycji 0x4E0000) |
| Partycje | nvs 0x9000/0x6000, factory 0x10000/0x4E0000, spiffs(LittleFS) 0x4F0000/0x300000, coredump 0x7F0000 → układ **8 MB** (Twój układ ma 16 MB) |
| Chip | ESP32-S3 (chip id 0x09) |
| Framework | Arduino + ESP-IDF `v5.5.4-dirty` (`idf-master-104-g43a8f6d`), build **26 sie 2026 17:43:27** |
| Środowisko | `esp32-s3-devkitc-1-psram` (plik `boards/ESP-General`) – wariant **bez ekranu**: piny TFT = -1, start prosto do aplikacji `WebUI` |
| Symbole / konfiguracja | Obraz jest **bez symboli i bez debug-info** (nie ma ELF-a). Odzyskać można tylko napisy (wersja, ścieżki, nazwy menu), nie kod źródłowy. |

**Bezpośrednia edycja BIN-a jak kodu źródłowego jest niemożliwa** i nie została wykonana. Oryginalny plik nie był
modyfikowany. BIN posłużył do ustalenia wersji i konfiguracji (env, układ partycji, IDF, data kompilacji); projekt
odtworzono z publicznych źródeł **github.com/pr3y/Bruce** – wybrano commit `d564ada6` (ostatni commit `dev`
sprzed 26.08.2026 17:43 UTC). W BIN-ie nie ma hasha commita, więc to dopasowanie jest *najbliższe*, nie dowiedzione
(wersja w firmware to po prostu `dev`).

## 2. Architektura (jedna nawigacja, trzy widoki)
```
 przyciski GPIO 4/5/6/7 ─┐                       ┌─> OLED SH1106 (renderer, animacje)
 WebUI WebSocket /ws ────┼─> kolejka zdarzeń ──> InputHandler() ─> flagi Up/Down/Sel/Esc ─> loopOptions()
 konsola szeregowa/cm ───┘   (nav_bus)                                   │
                                                                         └─> publikuje menu do nav_bus ─┬─> OLED
                                                                                                         └─> WebUI /ws
```
* Nie powstało drugie menu. `loopOptions()` (jedyna pętla menu Bruce) po każdej zmianie zaznaczenia publikuje
  tytuł, listę pozycji i indeks do `nav_bus`; OLED i WebUI tylko to **wyświetlają**.
* Naciśnięcie DOWN w przeglądarce → zdarzenie trafia do tej samej kolejki co fizyczny przycisk → `loopOptions`
  zmienia zaznaczenie → OLED i WebUI dostają nowy indeks. Fizyczny UP aktualizuje WebUI tą samą drogą.

### Nowe pliki (`src/core/oledui/`)
`nav_bus.*` (wspólny stan), `nav_publish.h` (hook), `nav_input.cpp` (przyciski → flagi Bruce), `button_logic.h`
(debounce/klik/hold), `oled_canvas.*`, `oled_font.h` (6×12 z polskimi znakami), `oled_icons.*`, `oled_ui.*`
(ekrany + animacje), `sh1106.*` (sterownik), `oled_task.cpp`, `nav_ws.cpp` (WebSocket), `gpio_guard.*`, `puci_config.h`, `puci.h`.

### Zmodyfikowane pliki istniejące
| Plik | Zmiana |
|---|---|
| `src/core/display.cpp` | `loopOptions`: publikacja menu (`nav::publishOptions`), `setBusy` przed uruchomieniem pozycji; `displayRedStripe` → toast na OLED/WebUI |
| `src/core/wifi/webInterface.cpp` | `webSessionValid()` (to samo cookie sesji), `puci::wsAttach/wsDetach` |
| `boards/ESP-General/interface.cpp` | `InputHandler()` i `_post_setup_gpio()` (start OLED + przycisków) |
| `boards/ESP-General/ESP-General.ini` | nowe środowiska `puci-oled-webui` i `puci-oled-webui-16mb` |
| `embedded_resources/web_interface/index.{html,css,js}` | panel „OLED ●” (podgląd menu, UP/DOWN/SELECT/BACK/HOME, status, pamięć/PSRAM); oryginalny WebUI/Navigator bez zmian |
| `.github/workflows/puci_build.yml`, `tests/host/*` | CI i testy na PC |

## 3. OLED SH1106
* Własny sterownik, **bit-bang I2C na GPIO 17/18** (SDA/SCL), adres 0x3C (auto-próba 0x3D). Celowo nie zajmuje `Wire`/`Wire1`
  – oba kontrolery I2C ESP32-S3 są używane przez Bruce (`bus_HAL`) dla modułów zewnętrznych.
* Brak migotania: jeden bufor, wysyłane są tylko zmienione strony (8-wierszowe pasy); 30 FPS; przyciemnienie po 60 s bezczynności.
* Ekrany: splash, **menu główne** (karuzela 32 px z płynnym przesuwem, 16 ikon, nazwa, kropki pozycji), **podmenu/listy**
  (5 wierszy, płynne przewijanie i animowane zaznaczenie, pasek przewijania, przewijany tekst długich nazw, checkboxy,
  polskie znaki), **ekran „uruchomione”** (spinner), **toast** komunikatów, **pasek statusu** (Wi-Fi, klient WebUI, wolny heap).
* Podgląd: `docs/puci/oled_screens.png`, `oled_icons.png`.

## 4. Przyciski
GPIO 4 UP, 5 DOWN, 6 SELECT, 7 BACK; `INPUT_PULLUP`, aktywne stanem niskim. Debounce 25 ms, odpytywanie co 5 ms w osobnym tasku.
* UP/DOWN: zdarzenie przy wciśnięciu + **auto-repeat** po 450 ms co 120 ms
* SELECT: zdarzenie przy wciśnięciu
* BACK: krótkie kliknięcie = wstecz; **przytrzymanie 900 ms = powrót do menu głównego** (`PUCI_BACK_HOLD_HOME=0` wyłącza)

### Kontrola konfliktów GPIO
1. **Kompilacja** (`gpio_guard.h`, `static_assert`): piny różne od siebie; poza zarezerwowanymi dla N16R8 (26–37 flash/PSRAM oktalny, 19/20 USB);
   nie są pinami strapping (0/3/45/46); brak kolizji z pinami środowiska (CC1101 9–13, SPI, grove 8/46, LED 40, FM 12). Test negatywny potwierdza, że
   np. `-DPUCI_BTN_UP=33` lub `TXLED=4` przerywają kompilację.
2. **Uruchomienie** (`checkRuntimeConflicts`): porównanie z pinami z konfiguracji Bruce (IR, RF, iButton, I2C, UART, GPS, SPI, CC1101).
   Kolizja → log na UART i toast.
Wynik dla Twojego układu: **brak konfliktów** (4,5,6,7,17,18 nie są używane przez domyślną konfigurację tego środowiska).

## 5. WebUI
Po zalogowaniu pojawia się przycisk **„OLED ●”** (prawy dolny róg): okno z aktualnym menu (tytuł, lista, zaznaczona pozycja, checkboxy),
przyciskami UP/DOWN/SELECT/BACK/HOME (+ ◀ ▶ dla klawiatury ekranowej), skrótami klawiszy (↑ ↓ Enter Backspace Home),
kliknięciem pozycji (przesuwa zaznaczenie prawdziwymi UP/DOWN, dwuklik = SELECT), toastami i statusem
(wersja, chip, uptime, heap/min/największy blok, **PSRAM**, flash, Wi-Fi, IP, liczba klientów, stan OLED).
Komunikacja: **WebSocket `/ws`** (JSON), z auto-reconnect; autoryzacja tym samym ciasteczkiem sesji co reszta WebUI.
Oryginalne funkcje WebUI (pliki, edytor, Serial Cmd, Navigator z podglądem ekranu) zostały zachowane.

## 6. Kompilacja
Wymagany jest PlatformIO i dostęp do internetu (platforma `pioarduino` 55.03.39 jest przypięta w `platformio.ini`).
```bash
git clone https://github.com/pr3y/Bruce.git && cd Bruce && git checkout d564ada6
# nałóż zmiany: skopiuj zawartość paczki PUCI_BRUCE_modified_files.zip na drzewo (lub: git apply puci.patch + skopiuj nowe pliki)
pip install platformio
pio run -e puci-oled-webui          # układ partycji identyczny jak w Twoim BIN-ie (8 MB)
# albo, żeby użyć całych 16 MB flash:
pio run -e puci-oled-webui-16mb
```
Wynik: `Bruce-puci-oled-webui.bin` (zmergowany obraz, jak Twój oryginał). Można też uruchomić workflow GitHub Actions
`PUCI OLED+WEBUI build` (zakładka Actions → Run workflow) i pobrać artefakt.

## 7. Flashowanie
Zachowaj kopię oryginału (masz ją już jako `Bruce-esp32-s3-devkitc-1-psram.bin`). Dla pewności zrób też zrzut całego flasha:
```bash
esptool.py --chip esp32s3 -p COMx read_flash 0x0 0x1000000 backup_16MB.bin
esptool.py --chip esp32s3 -p COMx --baud 460800 write_flash 0x0 Bruce-puci-oled-webui.bin
```
Przy wariancie `-16mb` zmienia się tablica partycji → pierwszy raz wgraj z `erase_flash` (ustawienia i LittleFS z układu 8 MB nie zostaną zachowane).
Przy wariancie 8 MB układ partycji się nie zmienia; zmergowany obraz obejmuje zakres 0x0–0x3F3900, więc nadpisuje też obszar NVS (0x9000) – zapisane ustawienia Bruce/Wi-Fi zostaną wyzerowane, a LittleFS (0x4F0000) pozostaje nietknięty.

## 8. Testy – co zrobiono, a czego nie
**Wykonane (na PC, `sh tests/host/run.sh`):**
* logika nawigacji/kolejki zdarzeń/JSON (przepełnienie kolejki, ten sam zestaw → tylko zmiana indeksu, obcinanie UTF-8),
* debounce, drgania styków, auto-repeat, klik/hold BACK,
* renderowanie wszystkich ekranów OLED do PNG (`docs/puci/*.png`), test wizualny,
* kompilacja-test `static_assert` GPIO (pozytywny i negatywny),
* test przeglądarkowy (Chromium) panelu WebUI z atrapą WebSocket (przyciski i klawisze wysyłają poprawne komendy, zaznaczenie się synchronizuje),
* kontrola składni sterownika/tasków względem atrap API Arduino.

**NIE wykonane – ograniczenia:**
* **Firmware nie został skompilowany ani wgrany** – środowisko, w którym pracowałem, nie ma dostępu do rejestru PlatformIO/PyPI, więc nie mogę dostarczyć gotowego
  `.bin`. Nie udaję, że go mam: to zadanie dla `pio run` / GitHub Actions. Pierwsza kompilacja może wymagać drobnych poprawek (zwłaszcza `nav_ws.cpp`,
  sprawdzony tylko względem nagłówków ESPAsyncWebServer, oraz `sh1106.cpp` – operacje na rejestrach GPIO).
* Nie testowano na sprzęcie: timing bit-bang I2C, zachowanie panelu SH1106 (offset kolumn +2 dla 1.3" SH1106; jeśli obraz jest przesunięty/odwrócony, ustaw `-DPUCI_OLED_FLIP=1`).
* Biblioteka ESPAsyncWebServer nie jest przypięta w repo Bruce (bierze się najnowsza) – nowsza wersja niż użyta w Twoim BIN-ie może zachowywać się inaczej.

**Ograniczenia funkcjonalne (wynikają z architektury Bruce):**
* Ten wariant płytki jest „headless”: aplikacje Bruce rysują na wirtualnym `tft`, nie na OLED-zie. OLED pokazuje **nawigację** (menu, podmenu, status,
  komunikaty `displayInfo/Error` jako toast), a ekran wnętrza aplikacji (np. wyniki skanu) jest widoczny w istniejącym WebUI → *Navigator*. Wiele aplikacji działa w tle,
  OLED pokazuje wtedy ekran „uruchomione” z nazwą pozycji; BACK wraca.
* Klawiatura ekranowa (wpisywanie haseł) przy 4 przyciskach: pionowo UP/DOWN + SELECT; ruch poziomy dostępny przyciskami ◀ ▶ w panelu WebUI.
* Aplikacja startowa pozostaje `WebUI` (jak w oryginale): po starcie uruchamia się łączenie z Wi-Fi – listę sieci można wybierać przyciskami.
* Nie usunięto żadnej funkcji Bruce (Wi-Fi, BLE, PSRAM, system plików, aplikacje); zmiany w rdzeniu to wyłącznie wywołania publikujące stan.
