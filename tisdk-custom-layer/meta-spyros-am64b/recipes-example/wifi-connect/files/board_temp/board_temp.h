#ifndef BOARD_TEMP_H
#define BOARD_TEMP_H
/* Includes */
#include <stdint.h>
#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

/* definitions */

/* types*/
typedef struct
{
    float soc_temp;
    float ddr4_temp;
}BoardTemp_Info_t;
/* global variables */
extern pthread_mutex_t boardtemp_mutex;

/* Functions */
extern int BoardTemp_Init(void);
extern bool BoardTemp_GetTemp(BoardTemp_Info_t *temp_array);
extern void BoardTemp_DeInit(void);

#ifdef __cplusplus
}
#endif

#endif
