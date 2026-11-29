#include "wpa_control/wifi_connect.h"
#include "server_app/server_app.h"
#include "rproc_app/rproc_app.h"
#include "movement_tracker/movement_tracker.h"

int main() {
    int rc = 0;

    rc = BoardTemp_Init();
    if (rc != 0)
    {
        return -1;
    }

    rc = Rproc_App_Init();
    if (rc != 0)
    {
        return -1;
    }

    rc = MovementTracker_App_Init();
    if (rc != 0)
    {
        return -1;
    }

    rc = Wifi_Init();

    if (rc != 0)
    {
        return -1;
    }

    rc = ServerApp_Init();

    if (rc != 0)
    {
        return -1;
    }

    return 0;
}
