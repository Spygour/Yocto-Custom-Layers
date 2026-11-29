#ifndef MOVEMENT_TRACKER_APP_H
#define MOVEMENT_TRACKER_APP_H
/* Includes */
#include <stdint.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

/* definitions */
#define RPMSG_NUM 2

/* Functions */
extern int MovementTracker_App_Init(void);
extern char *MovementTracker_App_GetInfo(ssize_t* msg_size);
extern void MovementTracker_App_DeInit(void);

#ifdef __cplusplus
}
#endif

#endif
