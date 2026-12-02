# Assignment 3 – Implementierung

Jede Phase endet mit einer kurzen Erklärung, **warum** es so gemacht wurde. Abgehakt wird nur mit Nachweis.

## Phasen

- [x] **Phase 0 – Werkzeuge.** MinGW (gcc) per `winget` installieren. Prüfen, ob CubeIDE ohne Oberfläche bauen kann (`headless-build`).
  *Nachweis:* `gcc --version` läuft; Headless-Build funktioniert oder ist als „Build in der IDE“ vermerkt.
  *Geprüft 2026-11-04:* WinLibs gcc 16.2.0 kompiliert und startet ein C11-Testprogramm. `headless-build.bat` hat eine Kopie von `work/start` mit 0 Fehlern und 0 Warnungen gebaut. Noch kein Commit, das Repository entsteht in Phase 1.

- [x] **Phase 1 – Projekt anlegen** *(du klickst, ich liste die Einstellungen)*.
  CubeIDE: *File → New → STM32 Project → Board Selector: NUCLEO-L432KC*, Name `Assignment3`, Ort `work/Assignment3`, „Initialize all peripherals with their default mode?“ → **No**.
  CubeMX:
  - Clock: HCLK **32 MHz** (wie `start`).
  - PA3: `GPIO_EXTI3`, Label `BUTTON`, External Interrupt Mode with **Falling** edge, **Pull-up**.
  - PA4: `GPIO_Output`, Label `LED_BLUE`, Output level **High**.
  - PA8: `GPIO_Output`, Label `LED_GREEN`, Output level **High**.
  - TIM16: Activated, Prescaler **31999**, Counter Period **9**.
  - NVIC: „TIM1 update interrupt and TIM16 global interrupt“ **an**, „EXTI line3 interrupt“ **an**.
  - Project Manager → Code Generator: „Generate peripheral initialization as a pair of '.c/.h' files per peripheral“ **an**.
  - Code generieren.

  Danach ich: `git init`, `.gitignore` (u. a. `Debug/`), erster Commit.
  *Nachweis:* leeres Projekt kompiliert; `git rev-parse --show-toplevel` = Projektordner.
  *Geändert und geprüft 2026-11-29:* Kein CubeMX-Lauf. Stattdessen Kursdemo `BIC3_MCSD_TIM15_as_internaltimer` (32 MHz, `.c/.h` je Peripherie) kopiert, in `Assignment3` umbenannt und die CubeMX-Ausgabe von Hand angepasst: TIM15 → TIM16 (`tim.c/.h`, PSC 31999, ARR 9, `TIM1_UP_TIM16_IRQn`), `gpio.c` mit PA3 EXTI fallend + Pull-up und PA4/PA8 Ausgang HIGH, Labels in `main.h`, `EXTI3_IRQHandler` und `TIM1_UP_TIM16_IRQHandler` in `stm32l4xx_it.c`. `Assignment3.ioc` passend editiert. `headless-build.bat` (CubeIDE 2.2.0): 0 errors, 0 warnings, sowohl `MODE_TIMER` als auch `MODE_EXTI`. Repository gab es schon.

- [x] **Phase 2 – `button_logic` mit Tests.** Erst die Tests in `tests/test_button_logic.c`, dann die Logik.
  Fälle `EdgeDetector`: HIGH→LOW = Flanke; LOW→LOW, HIGH→HIGH, LOW→HIGH = keine; Start bei gedrückter Taste = keine Flanke.
  Fälle `PressGate`: erste Annahme ja, zweite nein; nach < 20 ms HIGH nein; nach ≥ 20 ms HIGH wieder ja; LOW zwischendurch setzt die 20 ms zurück; Überlauf von `now_ms`.
  *Nachweis:* `gcc` baut und alle Tests laufen grün.
  *Geprüft 2026-11-12:* `gcc 16.2.0`, `-std=c11 -Wall -Wextra -Werror`, `tests/test_button_logic.exe`: 18 checks, 0 failures. Tests und Logik in einem Schritt geschrieben, ein roter Lauf vorab fehlt.

- [x] **Phase 3 – Timer-Modus.** `button_events` (Modus `MODE_TIMER`), Aufrufe in `stm32l4xx_it.c`, `main.c` (Kopf mit ID, Init, Poll).
  *Nachweis:* Build ohne Fehler und Warnungen. **Hardware-Prüfung (du):** Pro Druck toggeln Blau und Grün genau einmal; ohne Druck nichts; Analyzer zeigt PA3 fällt beim Drücken.
  *Stand 2026-11-12, pending CubeMX + hardware check:* `button_events.c/.h` geschrieben (Standard `DETECTION_MODE` = `MODE_TIMER`). Noch von Hand zu ergänzen nach Phase 1, nur in `USER CODE`-Bereichen: `stm32l4xx_it.c` mit `#include "button_events.h"` und `ButtonEvents_Handle(PATH_IRQ_HANDLER);` in `TIM1_UP_TIM16_IRQHandler` **vor** `HAL_TIM_IRQHandler`; `main.c` mit Dateikopf-ID, `ButtonEvents_Init();` nach der Initialisierung, `ButtonEvents_Poll();` in der Hauptschleife. Die LED- und Tastenlabels in CubeMX müssen `BUTTON`, `LED_BLUE`, `LED_GREEN` heißen. Nicht gebaut: kein CubeMX-Projekt, kein ARM-Compiler auf dem PC.
  *Stand 2026-11-29, pending hardware check:* Aufrufe in `stm32l4xx_it.c` und `main.c` eingetragen, Demo-Callback aus `main.c` entfernt. Build 0 errors, 0 warnings; Host-Tests 18 checks, 0 failures.
  *Geprüft 2026-11-29 (Hardware):* `timer_1` … `timer_3`, Rohdaten-Export aus Logic 2: pro Druck genau eine Flanke an PA4 und PA8, beim Loslassen und vor dem Druck keine; PA3 fällt beim Drücken. Latenzen 1,64–8,52 ms, also im Bereich 0–10 ms.

- [x] **Phase 4 – EXTI-Modus.** Eine Zeile auf `MODE_EXTI`, `PressGate` aktiv.
  *Nachweis:* Build ohne Fehler und Warnungen. **Hardware-Prüfung (du):** Pro Druck genau ein Toggle je LED, auch beim Loslassen keiner; Analyzer zeigt Prellen an PA3, aber nur eine LED-Flanke.
  *Stand 2026-11-12:* Code für beide Modi liegt in `button_events.c`; zusätzlich `ButtonEvents_Handle(PATH_IRQ_HANDLER);` in `EXTI3_IRQHandler` vor `HAL_GPIO_EXTI_IRQHandler`. Umschalten: `DETECTION_MODE` in `button_events.h`.
  *Stand 2026-11-29, pending hardware check:* Build mit `MODE_EXTI` 0 errors, 0 warnings.
  *Geprüft 2026-11-29 (Hardware):* `exti_1` … `exti_3`: pro Druck genau eine Flanke je LED, beim Loslassen keine; Latenzen 3,6 µs (blau) und 8,4 µs (grün). **Abweichung:** An PA3 war bei 24 MS/s kein Prellen zu sehen (je genau eine fallende und eine steigende Flanke). Das Entprellen ließ sich deshalb nicht auf der Hardware zeigen; abgedeckt nur durch die Host-Tests.

- [x] **Phase 5 – Messungen** *(du)*. Ich lege vorher `MEASUREMENTS.md` mit Tabellenvorlage und Anleitung an.
  Je Modus 3 Aufnahmen mit Kanal 0–2, Latenz von der ersten fallenden Flanke an PA3 bis zur ersten Flanke an PA4 bzw. PA8.
  Ablage: `measurements/timer_1.sal` … `exti_3.sal` und die Screenshots als `.png`.
  *Nachweis:* 6 Analyzer-Dateien, 6 Screenshots, 12 Werte in der Tabelle.
  *Geprüft 2026-11-29:* `measurements/` enthält 6 `.sal` und 6 `.png`. Die Marker-Paare in jeder `.sal` (aus `meta.json` gelesen) stimmen mit `MEASUREMENTS.md` überein. Kanäle laut Verkabelung: D0 = PA4, D1 = PA8, D2 = PA3. Diskussion und Bericht fehlen noch (Phase 6).

- [x] **Phase 6 – Bericht.** Tabelle mit allen 4 Wegen, kürzester und längster Wert markiert, Vergleichstext, Kommentar Handler vs. Callback. Export als PDF.
  *Nachweis:* PDF enthält alle Punkte aus R13; jeder Wert stammt aus deinen Messungen.
  *Geprüft 2026-11-29:* `report/report.pdf` (5 Seiten, aus `report/report.html` mit Edge headless erzeugt): Tabelle mit allen 4 Wegen, Min 3,625 µs und Max 8517,917 µs markiert, Vergleich Timer vs. EXTI, Kommentar Handler vs. Callback, Prellen, 6 Screenshots. Jede Zahl gegen die `.sal`-Marker und den Rohdaten-Export geprüft. Diskussion auch in `MEASUREMENTS.md`.
