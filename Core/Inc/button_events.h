/*
 * button_events.h - connects the button and the LEDs to button_logic.
 */

#ifndef BUTTON_EVENTS_H
#define BUTTON_EVENTS_H

#define MODE_TIMER 1
#define MODE_EXTI 2

/* Part 1: MODE_TIMER, part 2: MODE_EXTI. */
#define DETECTION_MODE MODE_TIMER

typedef enum {
    PATH_IRQ_HANDLER = 0,  /* blue LED */
    PATH_HAL_CALLBACK = 1, /* green LED */
    PATH_COUNT
} ButtonPath;

/* Starts TIM16 (timer mode) or enables EXTI3 (EXTI mode). */
void ButtonEvents_Init(void);

/* Toggles the LED of this path when a new press is detected. */
void ButtonEvents_Handle(ButtonPath path);

/* Call from the main loop (needed for debouncing in EXTI mode). */
void ButtonEvents_Poll(void);

#endif /* BUTTON_EVENTS_H */
