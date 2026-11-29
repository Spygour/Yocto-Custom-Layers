#ifndef I2C_CODEC_H
#define I2C_CODEC_H
/* Includes */
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

/* definitions */
#define I2C_CODEC_LEFT_ADC_VOL_REG 0x0
#define I2C_CODEC_RIGHT_ADC_VOL_REG 0x1
#define I2C_CODEC_LEFT_DAC_VOL_REG 0x2
#define I2C_CODEC_RIGHT_DAC_VOL_REG 0x3
#define I2C_CODEC_ANALOG_AUDIO_CTRL_REG 0x4
#define I2C_CODEC_DIGITAL_AUDIO_CTRL_REG 0x5
#define I2C_CODEC_POW_MNG_REG 0x6
#define I2C_CODEC_DIGITAL_AUDIO_RATE 0x7
#define I2C_CODEC_SAMPLING_RATE_REG 0x8
#define I2C_CODEC_ACTIVE_REG 0x9
#define I2C_CODEC_RESET_REG 0x0F

/* types*/

/* Functions */
extern int i2c_codec_init(void);
extern void i2c_codec_deinit(void);

#ifdef __cplusplus
}
#endif

#endif
