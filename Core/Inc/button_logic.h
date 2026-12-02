/*
 * button_logic.h - edge detection and debouncing for the button.
 * No HAL includes, so it can be tested on the PC.
 */

#ifndef BUTTON_LOGIC_H
#define BUTTON_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

/* Timer mode: finds a falling edge between two samples. */
typedef struct {
    bool previous_high;
} EdgeDetector;

void EdgeDetector_Init(EdgeDetector *d, bool level_high);

/* True when the level went from HIGH to LOW. */
bool EdgeDetector_Update(EdgeDetector *d, bool level_high);

/* EXTI mode: lets only one edge per press through. */
typedef struct {
    volatile bool armed; /* shared with the interrupt */
    bool released;
    uint32_t released_since_ms;
} PressGate;

void PressGate_Init(PressGate *g);

/* Call from the interrupt. True once per press. */
bool PressGate_TryAccept(PressGate *g);

/* Call from the main loop. Re-arms after the button was released for 20 ms. */
void PressGate_Update(PressGate *g, bool level_high, uint32_t now_ms);

#endif /* BUTTON_LOGIC_H */
