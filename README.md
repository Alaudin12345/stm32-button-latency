# Button-to-LED latency: timer polling vs. EXTI (STM32L432KC)

Firmware and measurements comparing two ways to detect a button press on a NUCLEO-L432KC with Click-Shield, and two places to react to it:

- **Timer polling:** TIM16 interrupts every 10 ms and checks the button.
- **EXTI:** the falling edge on the button pin raises an interrupt.

In both modes the IRQ handler toggles the blue LED and the HAL callback toggles the green LED. A logic analyzer measures the time from the button edge to each LED edge.

## Results

Latency in µs, three runs each (Saleae Logic 2, 24 MS/s):

| Path | Run 1 | Run 2 | Run 3 | Mean |
|---|---|---|---|---|
| Timer + IRQ handler | 6889.667 | 8509.208 | 1639.417 | 5679.431 |
| Timer + HAL callback | 6898.417 | **8517.917 (max)** | 1648.125 | 5688.153 |
| EXTI + IRQ handler | 3.667 | **3.625 (min)** | **3.625 (min)** | 3.639 |
| EXTI + HAL callback | 8.458 | 8.375 | 8.417 | 8.417 |

- Timer latency lies anywhere between 0 and 10 ms, depending on when the button is pressed within the sampling period.
- EXTI reacts within a few µs, and that time barely changes between runs.
- In the timer mode the HAL callback adds about 8.7 µs, in the EXTI mode about 4.8 µs. `HAL_TIM_IRQHandler` checks more flags before calling the callback than `HAL_GPIO_EXTI_IRQHandler` does.
- The button did not bounce in any capture. Debouncing is covered by unit tests.

Full report: [`report/report.pdf`](report/report.pdf). Discussion: [`MEASUREMENTS.md`](MEASUREMENTS.md). Captures and screenshots: [`measurements/`](measurements/).

## Hardware

| Signal | Pin |
|---|---|
| Button SW1 (active-low, pull-up) | PA3 (A2), EXTI3 |
| LED blue (active-low) | PA4 (A3) |
| LED green (active-low) | PA8 (D9) |
| LED red, unused, kept off | PA6 (A5) |

TIM16: 32 MHz / (31999 + 1) = 1 kHz, ARR = 9, so one interrupt every 10 ms.

## Code

| File | Role |
|---|---|
| `Core/Src/button_logic.c` | Edge detector (timer mode) and debounce gate (EXTI mode). No HAL, so it can be tested on the PC. |
| `Core/Src/button_events.c` | Connects the HAL, the LEDs and the logic. Also holds both HAL callbacks. |
| `Core/Src/stm32l4xx_it.c` | IRQ handlers call `ButtonEvents_Handle(PATH_IRQ_HANDLER)` before the HAL handler. |
| `Core/Inc/button_events.h` | `DETECTION_MODE` selects `MODE_TIMER` or `MODE_EXTI`. |
| `tests/test_button_logic.c` | Host unit tests for `button_logic`. |

## Build and run

1. Open the folder as a project in STM32CubeIDE (File → Import → Existing Projects into Workspace).
2. Set `DETECTION_MODE` in `Core/Inc/button_events.h`.
3. Build and flash (Run → Debug or Run).

Host tests (needs gcc):

```
gcc -std=c11 -Wall -Wextra -Werror -ICore/Inc tests/test_button_logic.c Core/Src/button_logic.c -o tests/test_button_logic
./tests/test_button_logic
```

Planning documents (`DESIGN.md`, `IMPLEMENTATION.md`, `QA.md`, `QA_REPORT.md`, `CODING_STANDARDS.md`, `CONTEXT.md`) are in German.
