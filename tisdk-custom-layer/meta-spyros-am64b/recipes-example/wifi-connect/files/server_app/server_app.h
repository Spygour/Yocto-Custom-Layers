#ifndef SERVER_APP_H
#define SERVER_APP_H
/* Includes */
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Typedefs */
typedef struct
{
  uint8_t diagnostics[2];
  uint16_t distance;
  uint16_t amplitude;
  uint16_t ambient_light;
  uint8_t tof_info[8];
  uint32_t version;
  uint32_t _type;
  uint32_t crc;
  uint32_t crcCalc;
}esp_lidar_data_t;

typedef struct
{
    uint64_t movement_time;
    uint64_t duration;
    bool     moveFlag;
}esp_movement_data_t;

typedef struct 
{
    esp_lidar_data_t lidar_data;
    esp_movement_data_t move_data;
}esp_p4data_t;


/* Functions */
extern int ServerApp_Init(void);

#ifdef __cplusplus
}
#endif

#endif
