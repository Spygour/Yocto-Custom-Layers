/* Includes */
#include "i2c_codec.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
/* Definitions */

/* Static declaration */

/* Static variables */
static int i2c_codec_fd = -1;

/* Static function */
static int i2c_write_reg(uint8_t reg, uint16_t value)
{
    uint8_t tx_buf[2];

    tx_buf[0] = reg << 1;
	tx_buf[0] = tx_buf[0] | ((uint8_t)((value>>8) & 0b1));

	tx_buf[1] = value & 0xFF; /* Bit 8 should be moved*/
    struct i2c_msg i2c_write_message[1] = 
    {
        {
            .addr = 0x1A,
            .flags = 0, /* I2C Write */
            .len = sizeof(tx_buf),
            .buf = tx_buf
        }
    };

    /* Add the write message to transaction data */
    struct i2c_rdwr_ioctl_data transaction = {
        .msgs = i2c_write_message,
        .nmsgs = 1
    };

    /* Start the i2c read */
    int ret = ioctl(i2c_codec_fd, I2C_RDWR, &transaction);
    if (ret < 0)
    {
        perror("I2C_RDWR");
        return -1;
    }

    if (ret != 1) {
        fprintf(stderr, "Incomplete I2C transaction: %d messages\n", ret);
        return -1;
    }

    return 0;
}

/* Global Functions*/
int i2c_codec_init(void)
{
    int status;
    i2c_codec_fd = open("/dev/i2c-0", O_RDWR);
    if (i2c_codec_fd < 0)
    {
        perror("open");
        return -1;
    }

    printf("I2c codec connected!\n");

    /* Reset */
    status = i2c_write_reg(I2C_CODEC_RESET_REG, 0x0);
    if (status < 0)
	{
		return -2;
	}

    printf("Wait for reset\n");
    /* Wait after reset */
    usleep(500000);
    

    printf("Start configure for reset\n");
    /* Enable power with mic disabled */
    status = i2c_write_reg(I2C_CODEC_POW_MNG_REG, 0x30);
    if (status < 0)
	{
		return -2;
	}

    /* Configure left adc channel */
    status = i2c_write_reg(I2C_CODEC_LEFT_ADC_VOL_REG, 0x21);
    if (status < 0)
	{
		return -2;
	}

    /* Configure right adc channel */
    status = i2c_write_reg(I2C_CODEC_RIGHT_ADC_VOL_REG, 0x21);
    if (status < 0)
	{
		return -2;
	}

    /* Configure left dac channel */
    status = i2c_write_reg(I2C_CODEC_LEFT_DAC_VOL_REG, 0x79);
    if (status < 0)
	{
		return -2;
	}

    /* Configure right dac channel */
    status = i2c_write_reg(I2C_CODEC_RIGHT_DAC_VOL_REG, 0x79);
    if (status < 0)
	{
		return -2;
	}

    /* Configure the analog audio path to be line */
    status = i2c_write_reg(I2C_CODEC_ANALOG_AUDIO_CTRL_REG, 0x10);
    if (status < 0)
	{
		return -2;
	}

    /* Configure the digital audio path */
    status = i2c_write_reg(I2C_CODEC_DIGITAL_AUDIO_CTRL_REG, 0x1);
    if (status < 0)
	{
		return -2;
	}

    /* Digital audio filter config */
    status = i2c_write_reg(I2C_CODEC_DIGITAL_AUDIO_RATE, 0xA);
    if (status < 0)
	{
		return -2;
	}

    /* Sampling rate */
    status = i2c_write_reg(I2C_CODEC_SAMPLING_RATE_REG, 0x0);
    if (status < 0)
	{
		return -2;
	}

    printf("Configuration finished, waiting ...\n");
    /* Delay for 500 ms */
    usleep(500000);

    /* Enable digital core */
    status = i2c_write_reg(I2C_CODEC_ACTIVE_REG, 0x1);
    if (status < 0)
	{
		return -2;
	}

    status = i2c_write_reg(I2C_CODEC_POW_MNG_REG, 0x20);
    if (status < 0)
	{
		return -2;
	}

    printf("Codec is ready and configured\n");
    return 0;
}

void i2c_codec_deinit(void)
{
    printf("Closing i2c codec device\n");
    if (i2c_codec_fd != -1)
    {
        close(i2c_codec_fd);
    }
}
