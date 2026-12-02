/*
 * Host tests for button_logic.
 * The module has no HAL dependency, so it runs on the PC.
 * Build: gcc -std=c11 -Wall -Wextra -Werror -ICore/Inc tests/test_button_logic.c Core/Src/button_logic.c -o tests/test_button_logic
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "button_logic.h"

#define RELEASE_MS 20U

static int g_checks = 0;
static int g_failures = 0;

static void check_bool(const char *name, bool actual, bool expected)
{
    g_checks++;
    if (actual != expected) {
        g_failures++;
        printf("FAIL %s: got %d, expected %d\n", name, (int)actual, (int)expected);
    }
}

static void test_edge_detector(void)
{
    EdgeDetector d;

    EdgeDetector_Init(&d, true);
    check_bool("HIGH -> LOW is an edge", EdgeDetector_Update(&d, false), true);
    check_bool("LOW -> LOW is none", EdgeDetector_Update(&d, false), false);
    check_bool("LOW -> HIGH is none", EdgeDetector_Update(&d, true), false);
    check_bool("HIGH -> HIGH is none", EdgeDetector_Update(&d, true), false);
    check_bool("second HIGH -> LOW is an edge", EdgeDetector_Update(&d, false), true);
}

static void test_edge_detector_starts_pressed(void)
{
    EdgeDetector d;

    EdgeDetector_Init(&d, false);
    check_bool("started pressed: no edge", EdgeDetector_Update(&d, false), false);
    check_bool("started pressed: release is no edge", EdgeDetector_Update(&d, true), false);
}

static void test_press_gate_accepts_once(void)
{
    PressGate g;

    PressGate_Init(&g);
    check_bool("first accept", PressGate_TryAccept(&g), true);
    check_bool("second accept", PressGate_TryAccept(&g), false);
}

static void test_press_gate_rearm_after_release(void)
{
    PressGate g;

    PressGate_Init(&g);
    (void)PressGate_TryAccept(&g);

    PressGate_Update(&g, true, 1000U);
    PressGate_Update(&g, true, 1000U + RELEASE_MS - 1U);
    check_bool("19 ms released: still closed", PressGate_TryAccept(&g), false);

    PressGate_Update(&g, true, 1000U + RELEASE_MS);
    check_bool("20 ms released: open again", PressGate_TryAccept(&g), true);
    check_bool("and closed after accepting", PressGate_TryAccept(&g), false);
}

static void test_press_gate_bounce_resets_release_time(void)
{
    PressGate g;

    PressGate_Init(&g);
    (void)PressGate_TryAccept(&g);

    PressGate_Update(&g, true, 100U);
    PressGate_Update(&g, false, 110U);
    PressGate_Update(&g, true, 115U);
    PressGate_Update(&g, true, 130U);
    check_bool("bounce: only 15 ms since last HIGH", PressGate_TryAccept(&g), false);

    PressGate_Update(&g, true, 135U);
    check_bool("20 ms since last HIGH", PressGate_TryAccept(&g), true);
}

static void test_press_gate_held_low_stays_closed(void)
{
    PressGate g;

    PressGate_Init(&g);
    (void)PressGate_TryAccept(&g);

    PressGate_Update(&g, false, 0U);
    PressGate_Update(&g, false, 5000U);
    check_bool("held pressed: closed", PressGate_TryAccept(&g), false);
}

static void test_press_gate_armed_ignores_update(void)
{
    PressGate g;

    PressGate_Init(&g);
    PressGate_Update(&g, false, 10U);
    PressGate_Update(&g, true, 20U);
    check_bool("armed gate stays armed", PressGate_TryAccept(&g), true);
}

static void test_press_gate_tick_overflow(void)
{
    PressGate g;
    uint32_t start = UINT32_MAX - 5U;

    PressGate_Init(&g);
    (void)PressGate_TryAccept(&g);

    PressGate_Update(&g, true, start);
    PressGate_Update(&g, true, start + 10U);
    check_bool("overflow: 10 ms released, closed", PressGate_TryAccept(&g), false);

    PressGate_Update(&g, true, start + RELEASE_MS);
    check_bool("overflow: 20 ms released, open", PressGate_TryAccept(&g), true);
}

int main(void)
{
    test_edge_detector();
    test_edge_detector_starts_pressed();
    test_press_gate_accepts_once();
    test_press_gate_rearm_after_release();
    test_press_gate_bounce_resets_release_time();
    test_press_gate_held_low_stays_closed();
    test_press_gate_armed_ignores_update();
    test_press_gate_tick_overflow();

    printf("%d checks, %d failures\n", g_checks, g_failures);
    return (g_failures == 0) ? 0 : 1;
}
