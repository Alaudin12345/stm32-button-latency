# Assignment 3 – Measurements

## Setup

- Logic analyzer channels: D0 = PA4 (blue LED, IRQ handler), D1 = PA8 (green LED, HAL callback), D2 = PA3 (button).
- 24 MS/s (resolution 41.7 ns), trigger on the falling edge of the button.
- Latency = falling edge on PA3 to the first edge on the LED. Marker pair 0 (red) measures blue, marker pair 1 (green) measures green.
- Part 1: `DETECTION_MODE = MODE_TIMER`, part 2: `DETECTION_MODE = MODE_EXTI` (`Core/Inc/button_events.h`).
- Debug build (`-O0`), SYSCLK 32 MHz.
- Files: `measurements/timer_1.sal` … `exti_3.sal` with a screenshot (`.png`) for each.

## Results

All values in µs. Shortest value **(min)**, longest value **(max)**.

| Path | Run 1 | Run 2 | Run 3 | Mean |
|---|---|---|---|---|
| Timer + IRQ handler | 6889.667 | 8509.208 | 1639.417 | 5679.431 |
| Timer + HAL callback | 6898.417 | **8517.917 (max)** | 1648.125 | 5688.153 |
| EXTI + IRQ handler | 3.667 | **3.625 (min)** | **3.625 (min)** | 3.639 |
| EXTI + HAL callback | 8.458 | 8.375 | 8.417 | 8.417 |

HAL callback minus IRQ handler: timer 8.750 / 8.708 / 8.708 µs, EXTI 4.792 / 4.750 / 4.792 µs.

## Discussion

**Timer vs. EXTI.** In timer mode, TIM16 checks the button only every 10 ms. The press is seen at the next update interrupt, so the latency lies between 0 and 10 ms, depending on when the button is pressed (here 1.6 to 8.5 ms, mean 5.7 ms). In EXTI mode, the edge itself raises the interrupt. The latency is about 3.6 µs (blue) and 8.4 µs (green) and varies by at most 0.08 µs. So EXTI reacts about 1000 times faster, and the delay hardly changes.

**IRQ handler vs. HAL callback.** The IRQ handler toggles blue first. Then the HAL IRQ handler runs and calls the callback, which toggles green. The difference is the HAL overhead:

- Timer: 8.7 µs. `HAL_TIM_IRQHandler` checks the capture/compare flags 1–4 before it handles the update flag and calls `HAL_TIM_PeriodElapsedCallback`.
- EXTI: 4.8 µs. `HAL_GPIO_EXTI_IRQHandler` only checks and clears the pending bit, then calls `HAL_GPIO_EXTI_Callback`.

The callback is easier to use because the HAL clears the flags, but it costs a few µs. With a 10 ms timer period that does not matter. In EXTI mode the callback takes more than twice as long as the handler.

In timer mode the two paths read PA3 about 8.7 µs apart. If the edge falls exactly between the two reads, green toggles one period (10 ms) before blue. This did not happen in the measurements.

**Bounce.** No bounce was visible on PA3 in any capture: exactly one falling and one rising edge per press. Each LED toggled exactly once per press and not on release. So the debouncing in EXTI mode (re-armed only after 20 ms HIGH) is only tested by the unit tests in `tests/test_button_logic.c`. In timer mode, the 10 ms sampling ignores shorter bounce anyway.
