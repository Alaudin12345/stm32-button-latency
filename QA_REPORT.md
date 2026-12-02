# Assignment 3 – QA-Bericht

- **Datum:** 2026-11-29
- **Commit:** `8ed9760f22815931dd26d2ecb89f20f1035682de` mit uncommitted changes (geändert: `Assignment3.launch`, `IMPLEMENTATION.md`, `MEASUREMENTS.md`; neu: `measurements/`, `report/`, `Session 0.sal`). Geprüft wurde der Arbeitsstand.
- **Prüfer:** unabhängige QA (`project-qa`), nur lesend; einzige geschriebene Datei ist dieser Bericht.
- **Grundlage:** `DESIGN.md`, `QA.md` (R1–R17), `CODING_STANDARDS.md`, `~/.claude/CLAUDE.md`. Außerhalb: `Drivers/` und Nicht-`USER CODE`-Teile der CubeMX-Dateien.
- Häkchen in `IMPLEMENTATION.md` und Commit-Texte wurden nur als Hypothesen behandelt; alles unten ist selbst geprüft.

## Zusammenfassung

| Status | Anzahl |
|---|---|
| Pass | 14 |
| Fail | 0 |
| Assumption | 2 (R14, R15) |
| Hardware check | 1 (R9) |

Keine Anforderung ist durchgefallen. Firmware baut in beiden Modi ohne Warnung, Host-Tests grün, alle 12 Messwerte, Mittelwerte, Min/Max und Differenzen stimmen mit den Markern in den `.sal`-Dateien und dem Rohdaten-Export überein. Offen sind kleinere Ungenauigkeiten in Bericht und Doku (Abschnitt „Qualität und Doku“) und das auf der Hardware nicht gezeigte Entprellen (R9).

## Build und Tests

| Prüfung | Befehl | Ergebnis |
|---|---|---|
| Firmware `MODE_TIMER` (Standard) | `cd Debug; make clean; make -j8 all` (GNU Tools for STM32 14.3.rel1, `-O0 -Wall`) | Exit 0, **0 Fehler, 0 Warnungen**. `text 8352, data 12, bss 1668`. |
| Firmware `MODE_EXTI` | Ohne Quelländerung: Kopie von `button_events.h` mit `MODE_EXTI` in einem Scratch-Ordner, per `-I<scratch>` vor `-I../Core/Inc`; `button_events.c`, `stm32l4xx_it.c`, `main.c` mit denselben Flags **plus `-Wextra`** neu kompiliert und mit den übrigen Objekten gelinkt | 0 Fehler, 0 Warnungen, Link ok. `nm`: `HAL_GPIO_EXTI_Callback` stark (T), `HAL_TIM_PeriodElapsedCallback` nur schwach (W, HAL-Default) – Umschaltung wirkt wie beabsichtigt. `git status` danach unverändert. |
| Host-Tests | `cd tests; gcc -std=c11 -Wall -Wextra -Werror -I../Core/Inc test_button_logic.c ../Core/Src/button_logic.c -o test_button_logic.exe && ./test_button_logic.exe` | `18 checks, 0 failures`, Exit 0 |
| Build-Artefakte | `git check-ignore` | `Debug/` und `tests/*.exe` sind ignoriert. |

## Nachprüfung der Messwerte

Quelle 1: `timingMarkers.pairs` aus `meta.json` jeder `.sal` (`unzip -p`). Quelle 2: Rohdaten-Export `digital.csv` (erste fallende Flanke BUTTON bei t = 0 bis zur ersten Flanke LED_BLUE/LED_GREEN danach). Ausgewertet mit einem Node-Skript im Scratchpad.

| Lauf | Marker blau [µs] | Marker grün [µs] | CSV blau / grün [µs] | Grün − Blau (exakt) | Tabelle `MEASUREMENTS.md` |
|---|---|---|---|---|---|
| timer_1 | 6889.667 | 6898.417 | 6889.667 / 6898.417 | 8.750 | stimmt |
| timer_2 | 8509.208 | 8517.917 | 8509.208 / 8517.917 | 8.708 | stimmt (Differenz dort 8.709, s. Q3) |
| timer_3 | 1639.417 | 1648.125 | 1639.417 / 1648.125 | 8.708 | stimmt |
| exti_1 | 3.667 | 8.458 | 3.667 / 8.458 | 4.792 | stimmt (Differenz dort 4.791, s. Q3) |
| exti_2 | 3.625 | 8.375 | 3.625 / 8.375 | 4.750 | stimmt |
| exti_3 | 3.625 | 8.418 | 3.625 / 8.417 | 4.792 | stimmt (Marker 1,4 ns neben der Flanke, in `MEASUREMENTS.md` erklärt) |

- Beide Marker-Paare starten in jeder Datei exakt auf der Trigger-Flanke.
- Mittelwerte nachgerechnet: Timer blau 5679.431, Timer grün 5688.153, EXTI blau 3.639, EXTI grün 8.417 µs – identisch mit Bericht.
- Min 3.625 µs, Max 8517.917 µs – identisch, korrekt markiert.
- Aufnahme-Einstellungen aus `meta.json`: 24 MS/s, Glitch-Filter `enabled: false` in allen sechs Dateien. `captureNotes` nennen Modus und Werte passend.
- Flanken je Kanal (CSV, nach dem Trigger): pro Aufnahme genau 1 fallende + 1 steigende Flanke an PA3, genau 1 Flanke an PA4 und genau 1 an PA8; beim Loslassen (0,13–0,28 s) und bis zum Ende (~2 s) keine weitere LED-Flanke.
- Kein Prellen sichtbar (bei 41,7 ns Auflösung).

## Anforderungen

| ID | Status | Nachweis |
|---|---|---|
| R1 TIM16 alle 10 ms | **Pass** | `Core/Src/tim.c:41-43` PSC 31999, ARR 9; Takt: `main.c:140-164` MSI 4 MHz × 16 / 2 = 32 MHz, APB2 DIV1 → TIM16 32 MHz; `.ioc` `APB2TimFreq_Value=32000000`. Timer-Latenzen 1,64 / 6,89 / 8,51 ms liegen alle in 0–10 ms. |
| R2 Timer-Handler → Blau nur bei HIGH→LOW | **Pass** | `stm32l4xx_it.c:224` `ButtonEvents_Handle(PATH_IRQ_HANDLER)` vor `HAL_TIM_IRQHandler` (226); `button_events.c:49-52` mit `EdgeDetector_Update`; Tests `test_edge_detector*` (7 Checks); timer_1..3: je 1 Flanke PA4 pro Druck, keine beim Loslassen. |
| R3 Timer-Callback → Grün | **Pass** | `button_events.c:74-79` nur `TIM16`; timer_1..3: je 1 Flanke PA8 pro Druck, 8,7 µs nach Blau. |
| R4 Handler/Callback unabhängig | **Pass** | Getrennte Zustände `s_edges[PATH_COUNT]`, `s_gates[PATH_COUNT]` (`button_events.c:15-16`), Index = Weg; in allen 6 Aufnahmen toggeln beide LEDs bei jedem Druck. |
| R5 Gleiche Toggle-Methode | **Pass** | Einzige Toggle-Stellen `button_events.c:51` und `:55`, beide `HAL_GPIO_TogglePin()`, werden von allen vier Wegen genutzt. |
| R6 EXTI fallende Flanke | **Pass** | `gpio.c:56-57` `GPIO_MODE_IT_FALLING`, `GPIO_PULLUP`; `.ioc` passend; EXTI-Latenzen 3,6 / 8,4 µs. |
| R7 EXTI-Handler → Blau | **Pass** | `stm32l4xx_it.c:209` vor `HAL_GPIO_EXTI_IRQHandler` (211); exti_1..3: je 1 Flanke PA4. |
| R8 EXTI-Callback → Grün | **Pass** | `button_events.c:81-86` nur `BUTTON_Pin`; exti_1..3: je 1 Flanke PA8. |
| R9 Prellen ≠ weiterer Druck | **Hardware check** | Logik: `PressGate` in `button_logic.c:22-61`, Tests für Bounce beim Loslassen, gehaltene Taste, Überlauf grün. Die Hardware-Hälfte des Kriteriums („trotz Prellen an PA3 nur eine Flanke je LED“) ist nicht belegt: in allen 6 Aufnahmen prellt PA3 gar nicht. **Schritte:** `MODE_EXTI` flashen; Prellen erzeugen (z. B. PA3 mit einem Draht mehrfach kurz an GND tippen oder einen prellenden Taster anschließen); Logic 2 mit 24 MS/s auf D0–D2, Trigger fallend D2. **Erwartet:** mehrere fallende Flanken an D2 innerhalb weniger ms, aber je genau eine Flanke an D0 und D1 pro Druck, keine beim Loslassen; ein zweiter Druck erst ≥ 20 ms nach dem Loslassen toggelt erneut. |
| R10 ID im Kopf von `main.c` | **Pass** | `main.c:7` `Assignment ID`. |
| R11 Geschichtet | **Pass** | `main.c` nur `ButtonEvents_Init()` (101) und `ButtonEvents_Poll()` (111); Logik in `button_logic`, HAL-Anbindung in `button_events`, wie `DESIGN.md` „Module“. |
| R12 3 Messungen je Teil, Screenshots, Dateien | **Pass** | `measurements/` enthält `timer_1..3` und `exti_1..3` je als `.sal` und `.png`; Kanäle LED_BLUE/LED_GREEN/BUTTON benannt; Screenshot `exti_3.png` angesehen (Marker, Notes, Werte). Hinweis: Ordner ist noch nicht committet. |
| R13 Tabelle, Min/Max, Vergleich, Kommentar | **Pass** | `MEASUREMENTS.md` und `report/report.html` Abschnitt 2–4: alle 4 Wege, Min/Max markiert, Vergleich Timer vs. EXTI, Kommentar Handler vs. Callback. Zahlen nachgerechnet (siehe oben). Kleinere inhaltliche Ungenauigkeiten: Q1–Q4. |
| R14 Bericht als PDF | **Assumption** | `report/report.pdf` existiert, `/Count 5` (5 Seiten), 6 eingebettete Bilder, Producer Skia (Edge), erzeugt 6 s nach `report.html`. Der Text des PDF ließ sich hier nicht extrahieren (kein `pdftoppm`/`pdftotext`). **Beweis:** PDF öffnen und prüfen, dass Seite 1 die Tabelle aus `report.html` mit „(longest)“ 8517.917 und „(shortest)“ 3.625 enthält. |
| R15 Jede Zeile erklärbar | **Assumption** | Kopfkommentare in allen eigenen Dateien vorhanden, `CONTEXT.md` erklärt die Begriffe. Ob jede Phase dem Nutzer erklärt wurde, ist aus dem Repo nicht prüfbar. **Beweis:** Nutzer bestätigt, dass er jede Zeile von `button_logic.c`, `button_events.c` und die `USER CODE`-Stellen erklären kann. |
| R16 Kommentare Englisch | **Pass** | Alle Kommentare in `button_logic.*`, `button_events.*`, `tests/test_button_logic.c` und den `USER CODE`-Bereichen von `main.c`, `stm32l4xx_it.c`, `tim.c` gelesen: Englisch. |
| R17 `CODING_STANDARDS.md` | **Pass** | Regel für Regel: S1 eigene Änderungen nur in `USER CODE` (`main.c`, `stm32l4xx_it.c`, `tim.c:38`); S2 Helfer und Daten `static` (`button_is_high`, `s_edges`, `s_gates`, `LED_PORTS`, `LED_PINS`); S3 Guards in beiden `.h`; S4 `button_logic` bindet nur `<stdbool.h>`/`<stdint.h>` ein; S5 siehe R11; N1–N3 ok (`PRESS_GATE_RELEASE_MS`); T1/T2 ok, kein `malloc`; I1 `armed` ist `volatile`; I2 `armed` wird von ISR nur true→false, von der Hauptschleife nur false→true geschrieben, kein Wettlauf; I3 kein `HAL_Delay`/Warten im ISR; F1 alle `if` mit Klammern; K1–K4 ok; B1 0 Warnungen beide Modi; B2 Tests mit `-Werror`. |

## Bugs

Kein Bug, der eine Anforderung verletzt. Ein Grenzfall:

- **B1 (gering) Timer-Modus: Grün kann vor Blau toggeln.** Handler- und Callback-Weg lesen PA3 getrennt, ca. 8,7 µs auseinander (`button_events.c:50`, aus `stm32l4xx_it.c:224` und über `HAL_TIM_IRQHandler`). **Fall:** Die fallende Flanke liegt genau zwischen den beiden `HAL_GPIO_ReadPin()`-Aufrufen eines Timer-Interrupts. Dann sieht der Handler noch HIGH, der Callback schon LOW: Grün toggelt in diesem Tick, Blau erst 10 ms später. Wahrscheinlichkeit pro Druck ≈ 8,7 µs / 10 ms ≈ 0,09 %. R4 bleibt erfüllt (beide toggeln je einmal), aber die Aussage in Bericht und `MEASUREMENTS.md` „Green therefore always comes after blue“ gilt im Timer-Modus nicht ausnahmslos.

## Qualität und Doku

- **Q1 „about 1500 times faster“ gilt nur für den Handler-Weg.** `MEASUREMENTS.md:52`, `report.html:57`. Nachgerechnet: Mittel Timer/EXTI blau = 5679,431 / 3,639 ≈ **1561**, grün = 5688,153 / 8,417 ≈ **676**, alle Wege zusammen ≈ 943. Der Satz sollte „IRQ-handler path“ nennen oder beide Faktoren angeben.
- **Q2 „Capture start“-Absatz passt nicht zu den Daten.** `MEASUREMENTS.md:63` sagt „all channels change … at once“. CSV `timer_1`: bei −10,976987 s wechseln nur LED_BLUE und LED_GREEN (0→1), BUTTON und Kanal 3–7 nicht; `exti_1`: nur D0–D2, Kanal 3–7 nicht. Die Erklärung „analyzer settling“ ist damit nicht belegt. Zudem sagt `report.html:68` „never before the press“, ohne diesen Effekt zu erwähnen – ein Leser der `.sal` sieht in `timer_1`/`exti_1` LED-Flanken vor dem Druck.
- **Q3 Rundung der Differenzen.** Tabelle „HAL callback − IRQ handler“ (`MEASUREMENTS.md:47`, `report.html`) nennt 8.709 (timer_2) und 4.791 (exti_1). Aus den Markern exakt: 8.708 µs (209 Samples) und 4.792 µs (115 Samples). Die Werte wurden aus bereits gerundeten Zahlen gebildet. Abweichung 1 ns, aber nicht „aus den Markern“.
- **Q4 `DESIGN.md` nicht synchron mit der Verkabelung.** `DESIGN.md` Abschnitt Hardware: „Kanal 0 = PA3 (Taste), Kanal 1 = PA4 (blau), Kanal 2 = PA8 (grün)“. Tatsächlich (alle `.sal`, Bericht, `MEASUREMENTS.md`): D0 = PA4, D1 = PA8, D2 = PA3. Verstößt gegen „Keep documentation synchronized with code“.
- **Q5 Konstante doppelt.** `PRESS_GATE_RELEASE_MS 20U` ist privat in `button_logic.c:7`; der Test definiert eigenes `RELEASE_MS 20U` (`tests/test_button_logic.c:13`), der Header-Kommentar nennt „20 ms“. **Fall:** Wird die Konstante auf 30 geändert, laufen `test_press_gate_rearm_after_release` und `..._tick_overflow` rot, obwohl die Logik korrekt ist. Klein; bewusst akzeptierbar.
- **Q6 Kein Bereichsschutz in `ButtonEvents_Handle(path)`.** `path` indiziert Arrays ohne Prüfung. Aufrufer sind nur die festen Konstanten, daher kein realer Fehler; ein Wert ≥ `PATH_COUNT` würde außerhalb des Arrays lesen/schreiben.
- **Q7 Repository-Stand.** `measurements/`, `report/`, die Messdoku und der Bericht sind nicht committet (CLAUDE.md: „Commit at logical milestones“). Untracked `Session 0.sal` im Projektwurzelordner (3,3 KB, nirgends referenziert) und eine IDE-Änderung in `Assignment3.launch` (`MEMORY_BLOCKS`) sollten vor dem Commit entschieden werden (aufnehmen, ignorieren oder vom Nutzer löschen lassen).
- **Q8 Prozess.** `IMPLEMENTATION.md` Phase 2 sagt selbst, dass Tests und Logik in einem Schritt entstanden; ein roter Testlauf vorab fehlt. Kein Codefehler, aber Abweichung vom test-first-Ablauf.
- Positiv: Fehlerpfad `HAL_TIM_Base_Start_IT` → `Error_Handler()` behandelt; EXTI-Pending-Bit wird vor dem Freigeben gelöscht (`button_events.c:42`); Timer-Modus sperrt EXTI3 (`:37`); `EdgeDetector_Init` mit aktuellem Pegel verhindert eine Scheinflanke beim Start; Überlauf von `HAL_GetTick()` korrekt und getestet; `.ioc` stimmt mit dem Code überein (TIM16 PSC/ARR, PA3/PA4/PA6/PA8, NVIC).

## Fehlende Funktionalität

- Keine Anforderung ohne Code. Alle Phasen 0–6 in `IMPLEMENTATION.md` haben die beschriebene Arbeit dahinter.
- Einzige Lücke im Nachweis: Entprellen (R9) nur auf dem PC getestet, auf der Hardware nicht gezeigt – in `IMPLEMENTATION.md` Phase 4 und im Bericht offen als Abweichung genannt.

## Bekannte Grenzen dieser QA

- Kein Board-Zugriff; Hardware-Aussagen stützen sich auf die 6 Aufnahmen (je ein Tastendruck).
- Ob die EXTI-Aufnahmen mit genau diesem Quellstand (nur `DETECTION_MODE` umgestellt) gemacht wurden, ist nicht beweisbar; die µs-Latenzen sind aber nur im EXTI-Modus möglich.
- PDF-Text nicht extrahiert (R14).
- `MODE_EXTI` wurde über eine Header-Kopie im Scratch-Ordner gebaut, nicht über den CubeIDE-Build; dieselben Compiler-Flags wie im Makefile, zusätzlich `-Wextra`.

## Nachtrag nach der QA (2026-11-29, Implementierung, nicht unabhängig geprüft)

- **Q1 behoben:** `MEASUREMENTS.md` und der Bericht nennen jetzt ≈940× im Mittel, ≈1560× für den Handler-Weg und ≈680× für den Callback-Weg.
- **Q2 behoben:** Der Absatz „Capture start“ beschreibt die Kanäle jetzt genau: `timer_1` D0/D1, `exti_1` D0–D2, Kanal 3–7 unverändert. Die Ursache ist als nicht geprüft markiert. Der Bericht erwähnt den Effekt statt „never before the press“.
- **Q3 behoben:** Die Differenzen werden aus den Sample-Zahlen gebildet: 8.750 / 8.708 / 8.708 µs und 4.792 / 4.750 / 4.792 µs.
- **Q4 behoben:** `DESIGN.md` nennt die Kanäle wie verkabelt (D0 = PA4, D1 = PA8, D2 = PA3).
- **Neu im Bericht und in `MEASUREMENTS.md`:** Grenzfall im Timer-Modus aus dem QA-Gespräch. Fällt die Flanke zwischen die beiden PA3-Lesezugriffe (≈8,7 µs Abstand, ≈0,09 % pro Druck), toggelt Grün 10 ms vor Blau. Der Grenzfall folgt aus R4 und ist als Einschränkung genannt.
- **R14:** Die PDF wurde neu erzeugt und alle 5 Seiten über die Windows-PDF-API als Bild gerendert und gelesen. Tabelle, Min/Max, Vergleich, Handler vs. Callback und 6 Screenshots sind enthalten.
- **Q5, Q6 bewusst offen:** keine Codeänderung kurz vor Abgabe; beide ohne realen Fehlerfall bei den festen Aufrufern.
- **Q7:** Commit folgt; `Session 0.sal` (Aufnahme des Nutzers) und die IDE-Änderung in `Assignment3.launch` bleiben uncommittet.
