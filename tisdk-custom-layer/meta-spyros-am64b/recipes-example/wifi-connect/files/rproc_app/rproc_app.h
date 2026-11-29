#ifndef RPROC_APP_H
#define RPROC_APP_H
/* Includes */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* definitions */
#define RPMSG_NUM 2

/* Functions */
extern int Rproc_App_Init(void);
extern uint16_t * Rproc_Get_AdcArray(void);
extern void Rproc_App_DeInit(void);

#ifdef __cplusplus
}
#endif

#endif
