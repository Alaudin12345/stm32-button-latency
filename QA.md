# Assignment 3 – Abnahmekriterien

Ergebnisse schreibt `project-qa` in `QA_REPORT.md`. **HW** = braucht Board oder Logic Analyzer.

| ID | Kriterium | Prüfung | HW |
|---|---|---|---|
| R1 | TIM16 läuft mit 10 ms. | CubeMX-Werte PSC 31999 / ARR 9 bei 32 MHz im Code; Timer-Latenzen im Analyzer liegen zwischen 0 und ~10 ms. | ja |
| R2 | Timer-Handler toggelt Blau nur bei HIGH→LOW. | Tests `EdgeDetector`; Code in `TIM1_UP_TIM16_IRQHandler` vor `HAL_TIM_IRQHandler`; Analyzer: Blau toggelt einmal pro Druck. | teils |
| R3 | Timer-Callback toggelt Grün bei derselben Flanke. | Code in `HAL_TIM_PeriodElapsedCallback` (nur TIM16); Analyzer: Grün toggelt einmal pro Druck. | teils |
| R4 | Handler und Callback unabhängig. | Zwei getrennte Zustände im Code; Analyzer: bei jedem Druck toggeln **beide** LEDs. | teils |
| R5 | Gleiche Toggle-Methode. | Alle vier Wege nutzen `HAL_GPIO_TogglePin()` (Code-Suche). | nein |
| R6 | EXTI auf fallender Flanke. | CubeMX-Einstellung im generierten `gpio.c`; EXTI-Latenzen im Analyzer im µs-Bereich. | teils |
| R7 | EXTI-Handler toggelt Blau. | Code in `EXTI3_IRQHandler` vor `HAL_GPIO_EXTI_IRQHandler`; Analyzer. | teils |
| R8 | EXTI-Callback toggelt Grün. | Code in `HAL_GPIO_EXTI_Callback` (nur PA3); Analyzer. | teils |
| R9 | Prellen ≠ weiterer Druck. | Tests `PressGate`; Analyzer: trotz Prellen an PA3 nur eine Flanke je LED, auch beim Loslassen. | teils |
| R10 | ID im Kopf von `main.c`. | Datei lesen. | nein |
| R11 | Geschichtet, Logik nicht in `main.c`. | `main.c` enthält nur Init- und Poll-Aufruf; Logik in `button_logic` / `button_events`. | nein |
| R12 | 3 Messungen je Teil, Screenshots, Dateien. | `measurements/` enthält 6 `.sal` + 6 `.png`. | ja |
| R13 | Tabelle, Min/Max markiert, Vergleich, Kommentar Handler vs. Callback. | Bericht lesen; Werte gegen Screenshots prüfen. | nein |
| R14 | Bericht als PDF. | PDF existiert und enthält R13. | nein |
| R15 | Jede Zeile erklärbar. | Jede Datei hat Kopf-Kommentar; jede Phase wurde dir erklärt; `CONTEXT.md` erklärt die Fachbegriffe. | nein |
| R16 | Kommentare auf Englisch. | Alle eigenen Dateien und `USER CODE`-Bereiche lesen. | nein |
| R17 | Code folgt `CODING_STANDARDS.md`. | Jede Regel S1–B2 gegen den Code prüfen; B1/B2 durch Build und Testlauf. | nein |
