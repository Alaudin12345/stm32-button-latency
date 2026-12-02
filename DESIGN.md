# Assignment 3 – Timer & EXTI: Design

Board: NUCLEO-L432KC + Click-Shield · Timer: **TIM16** · LED: **RGB_LED_BLUE**

## Ziel

Zwei Arten vergleichen, einen Tastendruck (fallende Flanke) zu erkennen:

- **Teil 1 – Timer-Polling:** TIM16 tastet die Taste alle 10 ms ab.
- **Teil 2 – EXTI:** Die Taste löst selbst einen Interrupt aus.

Gemessen wird jeweils die Latenz von der Flanke an der Taste bis zum Umschalten der LED. Jeder Teil hat zwei Wege: direkt im **IRQ-Handler** und im **HAL-Callback**.

## Anforderungen

| ID | Anforderung | Quelle |
|---|---|---|
| R1 | TIM16 erzeugt alle 10 ms einen Interrupt. | Teil 1 |
| R2 | Timer-IRQ-Handler: fallende Flanke erkannt (vorher HIGH, jetzt LOW) → blaue LED toggeln. | Teil 1 |
| R3 | Timer-HAL-Callback: dieselbe Auswertung → grüne LED toggeln. | Teil 1 |
| R4 | Handler und Callback werten unabhängig aus; keiner verbraucht das Ereignis des anderen. | Teil 1 |
| R5 | Überall dieselbe Toggle-Methode: `HAL_GPIO_TogglePin()`. | Teil 1 + 2 |
| R6 | Die Taste löst einen EXTI-Interrupt auf fallender Flanke aus. | Teil 2 |
| R7 | EXTI-IRQ-Handler → blaue LED toggeln. | Teil 2 |
| R8 | EXTI-HAL-Callback → grüne LED toggeln. | Teil 2 |
| R9 | Prellen der Taste zählt nicht als weiterer Tastendruck. | Teil 2, Hinweis |
| R10 | Assignment-ID im Dateikopf von `main.c`. | Objective |
| R11 | Geschichteter Aufbau, Aufgabenlogik nicht in `main.c`. | Implementation Notes |
| R12 | Je Teil 3 Messungen mit dem Logic Analyzer (Taste + beide LEDs), Screenshots und Analyzer-Dateien. | Measurement |
| R13 | Eine Tabelle mit allen 4 Wegen, kürzester und längster Wert markiert, Vergleichstext Timer vs. EXTI, Kommentar Handler vs. Callback. | Verification |
| R14 | Abgabe des Berichts als PDF. | Entscheidung Q8 |
| R15 | Jede Zeile ist erklärbar (Individual Verification). | Wunsch des Nutzers |
| R16 | Code-Kommentare auf Englisch. | Wunsch des Nutzers |
| R17 | Der Code folgt `CODING_STANDARDS.md`. | Bewertung: „code quality, modularity, structuring“ |

## Nicht-Ziele

- Keine Ausgabe über UART, kein Display, keine weiteren Peripherien.
- Kein gleichzeitiger Betrieb von Teil 1 und Teil 2 (beide brauchen die blaue LED im IRQ-Handler).
- Keine Optimierung der Latenz über das hinaus, was die Aufgabe vergleicht.

## Hardware

| Signal | Pin | Einstellung |
|---|---|---|
| Taste SW1 | PA3 (A2) | EXTI3, fallende Flanke, interner Pull-up |
| LED blau | PA4 (A3) | Ausgang, Startpegel HIGH (LED ist active-low → aus) |
| LED grün | PA8 (D9) | Ausgang, Startpegel HIGH |
| LED rot (unbenutzt) | PA6 (A5) | Ausgang HIGH = aus (Feedback A1: unbenutzte RGB-Kanäle aus) |
| TIM16 | intern | Takt 32 MHz, PSC 31999, ARR 9 → 10 ms |

**Rechnung TIM16:** 32 MHz / (31999 + 1) = 1 kHz, also 1 ms pro Zählschritt. 10 Schritte (ARR = 9, weil ab 0 gezählt wird) = 10 ms.

**Laut Schaltplan** (`work/nucleo32_click_shield_schematic_V3_BLACK.pdf`): Taste = R4 4,7 kΩ nach 3,3 V, SW1 nach GND → gedrückt = LOW. RGB-LED mit gemeinsamer Anode an 3,3 V → LOW = an; Blau über R3 150 Ω an A3, Grün über R2 220 Ω an D9.

**Logic Analyzer:** Kanal 0 = PA4 (blau), Kanal 1 = PA8 (grün), Kanal 2 = PA3 (Taste) (so verkabelt; geändert 2026-11-29, vorher 0 = PA3).

## Module

```
stm32l4xx_it.c   IRQ-Handler (CubeMX)  ──┐
HAL              Callbacks             ──┼──► button_events ──► button_logic
main.c           Init + Hauptschleife  ──┘        (HAL, LEDs)      (reine Logik, ohne HAL)
```

### `button_logic` – reine Logik, auf dem PC testbar

Kennt weder HAL noch Pins, nur Pegel (`bool`) und Zeit (`uint32_t` ms). Deshalb mit MinGW auf dem PC testbar.

- **`EdgeDetector`** (Teil 1): merkt sich den vorherigen Pegel.
  - `void EdgeDetector_Init(EdgeDetector *d, bool level_high)`: Startwert = aktueller Pegel, damit ein beim Start gedrückter Knopf keine Scheinflanke erzeugt.
  - `bool EdgeDetector_Update(EdgeDetector *d, bool level_high)`: `true` genau dann, wenn vorher HIGH und jetzt LOW.
- **`PressGate`** (Teil 2): lässt pro Tastendruck genau eine Flanke durch.
  - `void PressGate_Init(PressGate *g)`
  - `bool PressGate_TryAccept(PressGate *g)`: im Interrupt; `true` nur, wenn scharf, und macht sich danach unscharf.
  - `void PressGate_Update(PressGate *g, bool level_high, uint32_t now_ms)`: in der Hauptschleife; macht wieder scharf, wenn die Taste mindestens 20 ms durchgehend losgelassen (HIGH) war.

### `button_events` – Anwendung, verbindet HAL mit der Logik

- `#define DETECTION_MODE MODE_TIMER` bzw. `MODE_EXTI`: **die eine Zeile**, die zwischen Teil 1 und Teil 2 umschaltet.
- `void ButtonEvents_Init(void)`: startet je nach Modus TIM16 **oder** gibt den EXTI3-Interrupt frei.
- `void ButtonEvents_Handle(ButtonPath path)`: ein Aufruf für alle vier Wege. `path` ist einer von `PATH_IRQ_HANDLER` oder `PATH_HAL_CALLBACK`; der Weg bestimmt LED und eigenen Zustand.
- `void ButtonEvents_Poll(void)`: in der Hauptschleife; macht im EXTI-Modus die `PressGate`s wieder scharf.
- Enthält auch `HAL_TIM_PeriodElapsedCallback` und `HAL_GPIO_EXTI_Callback`; beide rufen `ButtonEvents_Handle(PATH_HAL_CALLBACK)`.

### CubeMX-Dateien (nur in `USER CODE`-Bereichen geändert)

- `stm32l4xx_it.c`: In `TIM1_UP_TIM16_IRQHandler` und `EXTI3_IRQHandler` **vor** dem HAL-Aufruf `ButtonEvents_Handle(PATH_IRQ_HANDLER)`. Danach ruft die HAL den Callback auf.
- `main.c`: Dateikopf mit ID, `ButtonEvents_Init()` nach der Initialisierung, `ButtonEvents_Poll()` in der Hauptschleife.

## Entscheidungen

| # | Entscheidung | Warum |
|---|---|---|
| D1 | Projekt aus der Kursdemo `BIC3_MCSD_TIM15_as_internaltimer`, CubeMX-Ausgabe von Hand auf TIM16/EXTI3/LEDs angepasst (geändert 2026-11-29, vorher: neues CubeIDE-Projekt) | Demo hat schon 32 MHz und `.c/.h` je Peripherie; spart den CubeMX-Lauf. `Assignment3.ioc` ist mitgezogen, damit ein späteres Neugenerieren dasselbe ergibt. |
| D2 | Ein Projekt, Modus per `#define` | Beide Teile brauchen die blaue LED im IRQ-Handler; zwei Projekte wären doppelter Code. |
| D3 | Zweite LED grün (PA8) | Rot (PA6) hängt mit D5 zusammen und hat Einschränkungen laut Pin-Plan. |
| D4 | `HAL_GPIO_TogglePin()` überall | Bekannt und leicht erklärbar; gleiche Methode macht Handler und Callback vergleichbar. |
| D5 | Getrennter Zustand pro Weg (zwei `EdgeDetector`, zwei `PressGate`) | Erfüllt R4: Ein gemeinsamer Zustand würde das Ereignis für den zweiten Weg verbrauchen. |
| D6 | Entprellen bei EXTI mit `PressGate` (wieder scharf nach 20 ms HIGH) | Fängt Prellen beim Drücken **und** beim Loslassen ab. Eine reine Sperrzeit nach dem Drücken würde das Loslass-Prellen übersehen. Die Latenz der ersten Flanke bleibt unverändert. |
| D7 | Kein Entprellen im Timer-Modus | Abtasten alle 10 ms entprellt von selbst, solange das Prellen kürzer als 10 ms ist. |
| D8 | Interner Pull-up an PA3 | Laut Schaltplan hat das Shield schon R4 (4,7 kΩ nach 3,3 V); SW1 zieht beim Drücken nach GND. Der interne Pull-up (~40 kΩ) ist damit doppelt, schadet aber nicht und hält den Pin auch ohne Shield definiert. |
| D9 | Reine Logik ohne HAL, Tests auf dem PC mit MinGW | Gewünscht (Q7); nur so ist die Logik ohne Board testbar. |
| D10 | `ButtonEvents_Handle(path)` statt vier einzelner Funktionen | Kleine Schnittstelle; Unterschiede stecken in einer Tabelle pro Weg. |
| D11 | CubeMX: Peripherie-Code als eigene `.c/.h`-Paare | Hält `main.c` klein (R11). |
| D12 | Code und Kommentare auf Englisch; Abgabe-Bericht (PDF, `MEASUREMENTS.md`) auf Englisch; Planungsdateien (DESIGN, IMPLEMENTATION, QA, CONTEXT) auf Deutsch | Der Kurs (MCSD-EN) und die Aufgabe sind englisch, also alles, was abgegeben wird. Die Planungsdateien liest nur du, zum Verstehen. |

## Risiken

- **Prellen länger als 10 ms** würde im Timer-Modus eine zweite Flanke erzeugen. Unwahrscheinlich; zeigt der Logic Analyzer.
- **Headless-Build** mit CubeIDE ist noch nicht geprüft. Geht er nicht, baust du in der IDE.
- **CubeIDE-Assistent** könnte einen Projektordner ablehnen, in dem schon diese Dokumente liegen. Dann Projekt anlegen und die Dokumente hineinverschieben.
