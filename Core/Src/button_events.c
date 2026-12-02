/*
 * button_events.c - toggles the blue LED in the IRQ handler and the green LED in the HAL callback.
 */

#include "button_events.h"

#include <stdbool.h>
#include <stdint.h>

#include "button_logic.h"
#include "main.h"
#include "tim.h"

/* Each path has its own state, so both paths see every press. */
static EdgeDetector s_edges[PATH_COUNT];
static PressGate s_gates[PATH_COUNT];

static GPIO_TypeDef *const LED_PORTS[PATH_COUNT] = { LED_BLUE_GPIO_Port, LED_GREEN_GPIO_Port };
static const uint16_t LED_PINS[PATH_COUNT] = { LED_BLUE_Pin, LED_GREEN_Pin };

static bool button_is_high(void)
{
    return HAL_GPIO_ReadPin(BUTTON_GPIO_Port, BUTTON_Pin) == GPIO_PIN_SET;
}

void ButtonEvents_Init(void)
{
    bool level = button_is_high();
    uint32_t path;

    for (path = 0U; path < (uint32_t)PATH_COUNT; path++) {
        EdgeDetector_Init(&s_edges[path], level);
        PressGate_Init(&s_gates[path]);
    }

#if DETECTION_MODE == MODE_TIMER
    HAL_NVIC_DisableIRQ(BUTTON_EXTI_IRQn);
    if (HAL_TIM_Base_Start_IT(&htim16) != HAL_OK) {
        Error_Handler();
    }
#else
    __HAL_GPIO_EXTI_CLEAR_IT(BUTTON_Pin);
    HAL_NVIC_EnableIRQ(BUTTON_EXTI_IRQn);
#endif
}

void ButtonEvents_Handle(ButtonPath path)
{
#if DETECTION_MODE == MODE_TIMER
    if (EdgeDetector_Update(&s_edges[path], button_is_high())) {
        HAL_GPIO_TogglePin(LED_PORTS[path], LED_PINS[path]);
    }
#else
    if (PressGate_TryAccept(&s_gates[path])) {
        HAL_GPIO_TogglePin(LED_PORTS[path], LED_PINS[path]);
    }
#endif
}

void ButtonEvents_Poll(void)
{
#if DETECTION_MODE == MODE_EXTI
    bool level = button_is_high();
    uint32_t now = HAL_GetTick();
    uint32_t path;

    for (path = 0U; path < (uint32_t)PATH_COUNT; path++) {
        PressGate_Update(&s_gates[path], level, now);
    }
#endif
}

#if DETECTION_MODE == MODE_TIMER
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM16) {
        ButtonEvents_Handle(PATH_HAL_CALLBACK);
    }
}
#else
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == BUTTON_Pin) {
        ButtonEvents_Handle(PATH_HAL_CALLBACK);
    }
}
#endif
