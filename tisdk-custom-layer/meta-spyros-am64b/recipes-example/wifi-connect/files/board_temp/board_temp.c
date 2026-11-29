/* Includes */
#include "board_temp.h"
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
static int boardtemp_i2c_fd = -1;
static BoardTemp_Info_t boardtemp_info;

pthread_mutex_t boardtemp_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_t boardtemp_thread;
/* Functions */
static int i2c_read_reg(int fd, uint8_t address, uint8_t reg, float* temp_float)
{
    uint8_t tx_buf[1] = {reg};
    uint8_t rx_buf[2] = {0, 0};

    /* Create a i2c read message */
    struct i2c_msg i2c_read_message[2] =
    {
        {
            .addr = address,
            .flags = 0, /* I2C WRITE */
            .len = sizeof(tx_buf),
            .buf = tx_buf
        },
        {
            .addr = address,
            .flags = I2C_M_RD, /* I2C WRITE */
            .len = sizeof(rx_buf),
            .buf = rx_buf
        }
    };
    /* Add the read message to transaction data */
    struct i2c_rdwr_ioctl_data transaction = {
        .msgs = i2c_read_message,
        .nmsgs = 2
    };
    /* Start the i2c read */
    int ret = ioctl(fd, I2C_RDWR, &transaction);
    if (ret < 0)
    {
        perror("I2C_RDWR");
        return -1;
    }

    if (ret != 2) {
        fprintf(stderr, "Incomplete I2C transaction: %d messages\n", ret);
        return -1;
    }
    /* Calculate the temperature */
    uint16_t unsigned_temp_raw = ((uint16_t)tx_buf[0] << 8) | ((uint16_t)tx_buf[1]);

    int16_t temp_raw = (int16_t)unsigned_temp_raw;

    *temp_float = temp_raw*0.0078125f;

    return 0;
}

void *boardtemp_task(void *arg)
{
    for (;;) {
        float board_temp_loc;
        float ddr_temp_loc;
        (void)i2c_read_reg(boardtemp_i2c_fd, 0x49, 0, &board_temp_loc);
        (void)i2c_read_reg(boardtemp_i2c_fd, 0x48, 0, &ddr_temp_loc);

        pthread_mutex_lock(&boardtemp_mutex);
        boardtemp_info.soc_temp = board_temp_loc;
        boardtemp_info.ddr4_temp = ddr_temp_loc;
        pthread_mutex_unlock(&boardtemp_mutex);

        sleep(1);
    }
    return NULL;
}

int BoardTemp_Init(void)
{
    boardtemp_i2c_fd = open("/dev/i2c-0", O_RDWR);
    if (boardtemp_i2c_fd < 0)
    {
        perror("open");
        return -1;
    }

    pthread_create(&boardtemp_thread, NULL, boardtemp_task, NULL);

    return 0;
}

void BoardTemp_DeInit(void)
{
    pthread_cancel(boardtemp_thread);
    if (boardtemp_i2c_fd != -1)
    {
        close(boardtemp_i2c_fd);
    }
}

bool BoardTemp_GetTemp(BoardTemp_Info_t *temp_array)
{
    pthread_mutex_lock(&boardtemp_mutex);
    temp_array->soc_temp = boardtemp_info.soc_temp;
    temp_array->ddr4_temp = boardtemp_info.ddr4_temp;
    pthread_mutex_unlock(&boardtemp_mutex);
    return true;
}
