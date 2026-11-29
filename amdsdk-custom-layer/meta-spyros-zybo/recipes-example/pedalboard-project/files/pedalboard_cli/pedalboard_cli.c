/* Includes */
#include "pedalboard_cli.h"
#include <stdio.h>      // scanf fget
#include <stdlib.h>     //printf scanf 
#include <string.h>     // strings checks
#include <inttypes.h>   // scanf uint64
#include <fcntl.h>      // open(), O_RDWR
#include <unistd.h>     // close(), usleep()
/* Definitions */

/* Static declaration */

/* Static variables */
static int pedalboard_fd = -1;

static char pedalboard_input[128];
static char pedalboard_command[32];
static int64_t pedalboard_value;

/* Static function */
static void pedalboard_help(void)
{
    printf("\n");
    printf("========== PedalBoard CLI Help ==========\n");
    printf("Usage: <command> <value>\n\n");

    printf("Available commands:\n");

    printf("  distmode       <0-%d>    Set distortion mode\n", (uint8_t)FUZZY_COPY);
    printf("  normalization <value>    Set normalization\n");
    printf("  highthres     <value>    Set high threshold (int32)\n");
    printf("  lowthres      <value>    Set low threshold (int32)\n");
    printf("  gain          <value>    Set gain (int8)\n");
    printf("  distshift     <value>    Set distortion shift (int8)\n");
    printf("  compressor    <value>    Set compressor\n");
    printf("  highpass      <value>    Set primary high-pass filter (int8)\n");
    printf("  lowpass       <value>    Set primary low-pass filter (int8)\n");
    printf("  highpass_sec  <value>    Set secondary high-pass filter (int8)\n");
    printf("  lowpass_sec   <value>    Set secondary low-pass filter (int8)\n");
    printf("  phase         <value>    Configure phase parameters\n");
    printf("  enable        <0|1>      Enable/disable pedalboard\n");

    printf("\n");
    printf("  help                     Display this help message\n");
    printf("  exit                     Exit CLI\n");
    printf("=========================================\n\n");
}

/* Global Functions*/
int pedalboard_cli_init(void)
{
    /* First start the kernel module */
    printf("Enable the pedalboard ip\n");
    system("modprobe pedalboard");
    usleep(300000);

    pedalboard_fd = open("/dev/pedalboard", O_RDWR);
    if (pedalboard_fd < 0)
    {
        perror("open");
        return -1;
    }
    return 0;
}

int pedalboard_cli_main(void)
{
    printf("pedalboard> ");
    fflush(stdout);

    if (!fgets(pedalboard_input, sizeof(pedalboard_input), stdin))
        return -2;

    if (sscanf(pedalboard_input, "%31s", pedalboard_command) != 1)
        return 2;  // Empty input

    /* help command */
    if (strcmp(pedalboard_command, "help") == 0)
    {
        pedalboard_help();
        return 0;
    }

    /* Exit command */
    if (strcmp(pedalboard_command, "exit") == 0)
        return -1;

    /* Parse command value */
    if (sscanf(pedalboard_input, "%*s %" SCNd64, &pedalboard_value) != 1)
    {
        printf("Missing or invalid value\n");
        return 2;
    }

    if (strcmp(pedalboard_command, "distmode") == 0)
    {
        if (pedalboard_value < 0 || pedalboard_value > FUZZY_COPY)
            return 1;

        PedalBoard_DistMode_t data = (PedalBoard_DistMode_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_MODE, &data) < 0)
            perror("ioctl distmode");
    }
    else if (strcmp(pedalboard_command, "normalization") == 0)
    {
        if (pedalboard_value < 0 || (uint64_t)pedalboard_value > UINT32_MAX)
            return 1;

        uint32_t data = (uint32_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_NORMALIZATION, &data) < 0)
            perror("ioctl normalization");
    }
    else if (strcmp(pedalboard_command, "highthres") == 0)
    {
        if (pedalboard_value < INT32_MIN || pedalboard_value > INT32_MAX)
            return 1;

        int32_t data = (int32_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_HIGH_THRESHOLD, &data) < 0)
            perror("ioctl highthres");
    }
    else if (strcmp(pedalboard_command, "lowthres") == 0)
    {
        if (pedalboard_value < INT32_MIN || pedalboard_value > INT32_MAX)
            return 1;

        int32_t data = (int32_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_LOW_THRESHOLD, &data) < 0)
            perror("ioctl lowthres");
    }
    else if (strcmp(pedalboard_command, "gain") == 0)
    {
        if (pedalboard_value < INT8_MIN || pedalboard_value > INT8_MAX)
            return 1;

        int8_t data = (int8_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_GAIN, &data) < 0)
            perror("ioctl gain");
    }
    else if (strcmp(pedalboard_command, "distshift") == 0)
    {
        if (pedalboard_value < INT8_MIN || pedalboard_value > INT8_MAX)
            return 1;

        int8_t data = (int8_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_DISTORTION_SHIFT, &data) < 0)
            perror("ioctl dist_shift");
    }
    else if (strcmp(pedalboard_command, "compressor") == 0)
    {
        if (pedalboard_value < 0 || (uint64_t)pedalboard_value > UINT32_MAX)
            return 1;

        uint32_t data = (uint32_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_COMPRESSOR, &data) < 0)
            perror("ioctl compressor");
    }
    else if (strcmp(pedalboard_command, "highpass") == 0)
    {
        if (pedalboard_value < INT8_MIN || pedalboard_value > INT8_MAX)
            return 1;

        int8_t data = (int8_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_HIGH_PASS, &data) < 0)
            perror("ioctl high_pass");
    }
    else if (strcmp(pedalboard_command, "lowpass") == 0)
    {
        if (pedalboard_value < INT8_MIN || pedalboard_value > INT8_MAX)
            return 1;

        int8_t data = (int8_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_LOW_PASS, &data) < 0)
            perror("ioctl low_pass");
    }
    else if (strcmp(pedalboard_command, "highpass_sec") == 0)
    {
        if (pedalboard_value < INT8_MIN || pedalboard_value > INT8_MAX)
            return 1;

        int8_t data = (int8_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_HIGH_PASS_1, &data) < 0)
            perror("ioctl highpass_sec");
    }
    else if (strcmp(pedalboard_command, "lowpass_sec") == 0)
    {
        if (pedalboard_value < INT8_MIN || pedalboard_value > INT8_MAX)
            return 1;

        int8_t data = (int8_t)pedalboard_value;

        if (ioctl(pedalboard_fd, WR_LOW_PASS_1, &data) < 0)
            perror("ioctl lowpass_sec");
    }
    else if (strcmp(pedalboard_command, "phase") == 0)
    {
        if (pedalboard_value < 0 || pedalboard_value > 0x1FFFFFF)
            return 1;

        phase_cfg_t data;
        data.enable = ((pedalboard_value & 0x1) == 0x1) ? true : false;
        data.inc = (uint8_t )((pedalboard_value >> 1u) & 0x3);
        data.max_value = (uint8_t)((pedalboard_value >> 3u) & 0x7);
        data.max_time = (uint8_t)((pedalboard_value >> 6u) & 0x7);
        if (ioctl(pedalboard_fd, WR_PHASE, &data) < 0)
            perror("ioctl phase");
    }
    else if (strcmp(pedalboard_command, "enable") == 0)
    {
        bool data = (pedalboard_value == 0) ? false : true;

        if (ioctl(pedalboard_fd, WR_ENABLE, &data) < 0)
            perror("ioctl enable");
    }
    else
    {
        printf("Unknown command\n");
        return 2;
    }

    return 0;
}

void pedalboard_cli_deinit(void)
{
    printf("Disconnect from the pedalboard\n");
    if (pedalboard_fd > 0)
    {
        close(pedalboard_fd);
    }

    printf("Closing the kernel\n");
    system("rmmod pedalboard");
}
