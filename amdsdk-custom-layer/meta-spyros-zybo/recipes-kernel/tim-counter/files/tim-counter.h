#ifndef TIM_COUNTER_H
#define TIM_COUNTER_H
/* Includes */
#include <linux/types.h> /* u32, u16, bool */
/* Definitions */
#define TIM_CFG_OFFSET 0x00U
#define TIM_PRESCALER_OFFSET 0X04U
#define TIM_RESULT_L_OFFSET 0x08U
#define TIM_RESULT_H_OFFSET 0x0CU
#define TIM_INFO_OFFSET 0x10U
#define TIM_ISR_CTRL_OFFSET 0x14U

#define TIM_RESET 0x0
#define TIM_EN (0x1U << 3U)
#define TIM_ISR_EN (0x1U << 4U)

#define TIM_EDGE_TYPE 0x1U
#define TIM_OVERFLOW 0x2U

#define TIM_NO_MODE 0x0U
#define TIM_RISING_MODE 0x1U
#define TIM_FALLING_MODE 0x2U
#define TIM_BOTH_EDGES 0x3U
#define TIM_RISING_EDGE_MEASURE 0x4U
#define TIM_FALLING_EDGE_MEASURE 0x5U
/* Types */

/* Global variables */

/* Global functions */

#endif