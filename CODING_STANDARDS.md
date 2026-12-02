# Assignment 3 – Coding Standards

Regeln für den Code dieses Projekts. Allgemeine Regeln stehen in `~/.claude/CLAUDE.md` und werden hier nicht wiederholt. Was gebaut wird, steht in `DESIGN.md`; hier steht, **wie** der Code geschrieben wird.

Quellen: **BARR-C:2018** (Barr Group, Embedded C Coding Standard), **MISRA C:2012**, die Konventionen von **STM32CubeMX/HAL** und die Aufgabe.

## Struktur

| # | Regel | Quelle |
|---|---|---|
| S1 | In CubeMX-generierten Dateien nur zwischen `/* USER CODE BEGIN … */` und `/* USER CODE END … */` schreiben. | CubeMX: Code außerhalb wird beim Neugenerieren überschrieben. |
| S2 | Ein Modul = eine `.c` und eine `.h`. Die `.h` enthält nur die öffentliche Schnittstelle; alles andere in der `.c` ist `static`. | BARR-C |
| S3 | Jede `.h` hat einen Include-Guard. | BARR-C |
| S4 | `button_logic` bindet keine HAL- oder CMSIS-Header ein. | DESIGN D9: nur so auf dem PC testbar. |
| S5 | `main.c` enthält nur Initialisierung und die Aufrufe in der Hauptschleife. | Aufgabe: „Avoid implementing all assignment-specific logic in main.c.“ |

## Namen

| # | Regel | Beispiel | Quelle |
|---|---|---|---|
| N1 | Öffentliche Funktionen und Typen beginnen mit dem Modulnamen: `Modul_Verb`. | `EdgeDetector_Update`, `ButtonEvents_Init` | BARR-C; gleicher Stil wie die HAL (`HAL_GPIO_TogglePin`). |
| N2 | Makros, Konstanten und Enum-Werte in `UPPER_SNAKE_CASE`. | `MODE_TIMER`, `PATH_IRQ_HANDLER` | BARR-C |
| N3 | Keine nackten Zahlen im Code; jede Zahl mit Bedeutung bekommt einen Namen. | `PRESS_GATE_RELEASE_MS` statt `20` | BARR-C |

## Typen

| # | Regel | Quelle |
|---|---|---|
| T1 | Ganzzahlen mit fester Breite aus `<stdint.h>` (`uint32_t`), Wahrheitswerte als `bool` aus `<stdbool.h>`. | BARR-C |
| T2 | Kein dynamischer Speicher (`malloc`, `free`). | MISRA C:2012 Rule 21.3 |

## Interrupts

| # | Regel | Quelle |
|---|---|---|
| I1 | Variablen, die ein Interrupt **und** die Hauptschleife benutzen, sind `volatile`. | BARR-C; sonst darf der Compiler den Wert in einem Register zwischenspeichern. |
| I2 | Zwischen Interrupt und Hauptschleife geteilte Variablen nur als einzelne Lese- oder Schreibzugriffe auf `bool` oder `uint32_t`; kein Lesen-Ändern-Schreiben über beide Seiten. | Cortex-M4: ein ausgerichteter 32-Bit-Zugriff ist ein Befehl und kann nicht unterbrochen werden; `x++` sind drei. |
| I3 | Code im Interrupt ist kurz und wartet nie: kein `HAL_Delay()`, keine Warteschleifen. | HAL: `HAL_Delay()` zählt mit dem SysTick-Interrupt; in einem Interrupt gleicher Priorität läuft der nie, und `HAL_Delay()` kehrt nie zurück. Kurze Interrupts verfälschen außerdem die Latenzmessung nicht. |

## Form

| # | Regel | Quelle |
|---|---|---|
| F1 | Geschweifte Klammern um jeden `if`-, `else`-, `for`- und `while`-Körper, auch bei einer Zeile. | MISRA C:2012 Rule 15.6, BARR-C |

## Kommentare

| # | Regel | Quelle |
|---|---|---|
| K1 | Kommentare auf Englisch. | Nutzerwunsch (R16) |
| K2 | Jede eigene Datei beginnt mit einem Kopfkommentar: wozu das Modul da ist. | BARR-C |
| K3 | Kommentare erklären das **Warum**; was der Code tut, zeigt der Code. | BARR-C |
| K4 | Kopf von `main.c` enthält die Assignment-ID. | Aufgabe (R10) |

## Build und Tests

| # | Regel | Quelle |
|---|---|---|
| B1 | Die Firmware baut mit 0 Fehlern und 0 Warnungen (CubeIDE-Standard `-Wall`). | Projekt-Entscheidung |
| B2 | PC-Tests bauen mit `gcc -std=c11 -Wall -Wextra -Werror`. | Projekt-Entscheidung |
