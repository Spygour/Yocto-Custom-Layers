#include "i2c_codec/i2c_codec.h"
#include "pedalboard_cli/pedalboard_cli.h"

int main(void) {
    int rc = 0;

    rc = i2c_codec_init();
    if (rc != 0)
    {
        return -1;
    }

    i2c_codec_deinit();

    /* Deactivate and activate back errata with fpga clock */
    rc = i2c_codec_init();
    if (rc != 0)
    {
        return -1;
    }

    rc = pedalboard_cli_init();
    if (rc != 0)
    {
        return -1;
    }
    
    while(1)
    {
        rc = pedalboard_cli_main();
        if (rc == 0) 
        {
            printf("Data is sent to the pedalboard kernel\n");
        }
        else if (rc == 1)
        {
            printf("Try again wrong value\n");
        }
        else if (rc == 2)
        {
            printf("Try again wrong command or empty\n");
        }
        else if (rc == -1)
        {
            printf("Exit pressed\n");
            break;
        }
        else
        {
            printf("error exiting\n");
            break;
        }
    }
    pedalboard_cli_deinit();
    i2c_codec_deinit();

    return 0;
}