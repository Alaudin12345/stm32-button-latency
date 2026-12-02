/*
 * button_logic.c - edge detection and debouncing for the button.
 */

#include "button_logic.h"

#define PRESS_GATE_RELEASE_MS 20U

void EdgeDetector_Init(EdgeDetector *d, bool level_high)
{
    d->previous_high = level_high;
}

bool EdgeDetector_Update(EdgeDetector *d, bool level_high)
{
    bool edge = d->previous_high && !level_high;

    d->previous_high = level_high;
    return edge;
}

void PressGate_Init(PressGate *g)
{
    g->armed = true;
    g->released = false;
    g->released_since_ms = 0U;
}

bool PressGate_TryAccept(PressGate *g)
{
    if (!g->armed) {
        return false;
    }
    g->armed = false;
    return true;
}

void PressGate_Update(PressGate *g, bool level_high, uint32_t now_ms)
{
    if (g->armed) {
        return;
    }

    if (!level_high) {
        /* A bounce while releasing restarts the 20 ms. */
        g->released = false;
        return;
    }

    if (!g->released) {
        g->released = true;
        g->released_since_ms = now_ms;
        return;
    }

    /* Unsigned subtraction also works when the tick counter overflows. */
    if ((now_ms - g->released_since_ms) >= PRESS_GATE_RELEASE_MS) {
        g->released = false;
        g->armed = true;
    }
}
