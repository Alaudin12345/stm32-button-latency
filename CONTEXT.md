# Begriffe

- **Fallende Flanke:** Wechsel des Pegels von HIGH nach LOW. Hier: der Moment, in dem die Taste gedrückt wird (Pull-up hält den Pin sonst auf HIGH).
- **Pull-up:** Widerstand nach 3,3 V, der einen offenen Eingang sicher auf HIGH hält.
- **Active-low LED:** leuchtet bei LOW am Pin. Für die Messung egal, weil jede Flanke an der LED zählt.
- **Latenz:** Zeit von der fallenden Flanke an der Taste bis zur ersten Flanke an der LED.
- **Polling (Abtasten):** Der Timer schaut alle 10 ms nach dem Pegel. Ein Druck wird erst beim nächsten Abtasten bemerkt, deshalb schwankt die Latenz zwischen 0 und 10 ms.
- **EXTI (External Interrupt):** Die Hardware meldet die Flanke sofort selbst. Latenz im µs-Bereich, kaum Schwankung.
- **IRQ-Handler:** Die Funktion, die der Prozessor bei einem Interrupt direkt anspringt (`TIM1_UP_TIM16_IRQHandler`, `EXTI3_IRQHandler`).
- **HAL-Callback:** Eine Funktion, die die HAL **aus** dem IRQ-Handler heraus aufruft, nachdem sie Flags geprüft und gelöscht hat. Deshalb etwas später als der Handler.
- **Prellen (Bouncing):** Ein mechanischer Kontakt öffnet und schließt beim Drücken und Loslassen mehrmals in wenigen ms und erzeugt so mehrere Flanken.
- **Entprellen:** Diese Zusatzflanken ignorieren. Hier über `PressGate`: nach einer angenommenen Flanke erst wieder scharf, wenn die Taste 20 ms durchgehend losgelassen war.
- **Weg (Path):** Einer der vier gemessenen Abläufe: Timer-Handler, Timer-Callback, EXTI-Handler, EXTI-Callback.
- **PSC / ARR:** Vorteiler und Endwert des Timers. Periode = (PSC + 1) × (ARR + 1) / Takt.
