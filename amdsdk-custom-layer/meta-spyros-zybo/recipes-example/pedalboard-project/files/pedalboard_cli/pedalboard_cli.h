#ifndef PEDALBOARD_CLI_H
#define PEDALBOARD_CLI_H
/* Includes */
#include <stdint.h>
#include <stdbool.h> // bool, true, false
#include <linux/types.h> /* u32, u16, bool */
#include <linux/ioctl.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Definitions */
#define PEDAL_IOC_MAGIC 'P'

typedef enum
{
    RAW_OUTPUT = 0,
    DISTORTION = 1,
    FUZZY = 2,
    FUZZY_COPY = 3,
}PedalBoard_DistMode_t;


typedef struct
{
    bool enable;
    uint8_t inc;
    uint8_t max_value;
    uint8_t max_time;
}phase_cfg_t;

#define WR_MODE _IOW(PEDAL_IOC_MAGIC, 1, PedalBoard_DistMode_t)
#define WR_NORMALIZATION _IOW(PEDAL_IOC_MAGIC, 2, uint32_t)
#define WR_HIGH_THRESHOLD _IOW(PEDAL_IOC_MAGIC, 3, int32_t)
#define WR_LOW_THRESHOLD _IOW(PEDAL_IOC_MAGIC, 4, int32_t)
#define WR_GAIN _IOW(PEDAL_IOC_MAGIC, 5, int8_t)
#define WR_DISTORTION_SHIFT _IOW(PEDAL_IOC_MAGIC, 6, int8_t)
#define WR_COMPRESSOR _IOW(PEDAL_IOC_MAGIC, 7, uint32_t)
#define WR_HIGH_PASS _IOW(PEDAL_IOC_MAGIC, 8, int8_t)
#define WR_LOW_PASS _IOW(PEDAL_IOC_MAGIC, 9, int8_t)
#define WR_PHASE _IOW(PEDAL_IOC_MAGIC, 10, phase_cfg_t)
#define WR_ENABLE _IOW(PEDAL_IOC_MAGIC, 11, bool)
#define WR_HIGH_PASS_1 _IOW(PEDAL_IOC_MAGIC, 12, int8_t)
#define WR_LOW_PASS_1 _IOW(PEDAL_IOC_MAGIC, 13, int8_t)

/* Functions */
int pedalboard_cli_init(void);
int pedalboard_cli_main(void);
void pedalboard_cli_deinit(void);
#ifdef __cplusplus
}
#endif

#endif
