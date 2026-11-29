/* Includes */
#include "movement_tracker.h"
#include <fcntl.h>
#include <string.h>
#include <iostream>
#include <sys/socket.h>
#include <sys/un.h>
#include <cstring>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string>
#include <thread>
#include <chrono>
#include <mutex> 

/* Definitions */

/* Types and classes */
class MovementTrack {
private:
    const std::string kernel_path = "/lib/modules/movement_tracker";
    char buf[128];
    ssize_t buf_size;
    uint8_t error;
    std::mutex mtx;
public:
    MovementTrack() {
        
    }

    ~MovementTrack() {

    }
    bool init(void);

    void deinit(void);

    int Read_MovementInfo(void);

    char* Get_MovementInfo(ssize_t* msg_size);

    void Set_Error(uint8_t err);

    uint8_t Get_Error(void);
};

/* Static and global variables */

static MovementTrack movementTrackGpio;

/* Static functions */
bool MovementTrack::init(void) {
    std::cout << "Remove at first the movement tracker kernel module\n";
    int status = 0;
    int kernel_module_fd;

    /* First stop the kernel module */
    system("rmmod movement_tracker");

    usleep(300000);
    status = system("modprobe movement_tracker");

    if (status != 0)
    {
        std::cerr << "[ERROR] didnt load with success the movement_tracker. Status: " << status << " Errno: " << errno << std::endl;
        return false; 
    }

    std::cout << "Movement tracker started \n";
    return true;
}

void MovementTrack::deinit(void)
{
    std::cout << "Call of movementTrack De Init \n";
}

int MovementTrack::Read_MovementInfo(void)
{
    int ret = 0;
    mtx.lock();
    /* First open the movement tracker chrdev */
    int movement_tracker_dev_fd = open("/dev/movement-tracker", O_RDONLY);
    if (movement_tracker_dev_fd < 0)
    {
        perror("open");
        mtx.unlock();
        return -1;
    }

    /* Read the movement info */
    buf_size = read(movement_tracker_dev_fd, buf, sizeof(buf));
    if (buf_size < 0) {
        perror("read");
        mtx.unlock();
        return -2;
    }

    /* Close back */
    close(movement_tracker_dev_fd);
    mtx.unlock();
    return ret;
}

void MovementTrack::Set_Error(uint8_t err)
{
    error = err;
}

uint8_t MovementTrack::Get_Error(void)
{
    return error;
}

char* MovementTrack::Get_MovementInfo(ssize_t *msg_size) 
{
    *msg_size = buf_size; 
    return buf;
}

/* C external functions*/
extern "C" int MovementTracker_App_Init(void) {

    if (!movementTrackGpio.init()){
        return -1;
    }
    return 0;
}

extern "C" void MovementTracker_App_DeInit(void) {
    movementTrackGpio.deinit();
}

extern "C" char * MovementTracker_App_GetInfo(ssize_t* msg_size) {
    int n = movementTrackGpio.Read_MovementInfo();
    if (n < 0) {
        movementTrackGpio.Set_Error(1);
        return nullptr;
    }
    return movementTrackGpio.Get_MovementInfo(msg_size);
}
