/* Includes */
#include <ifaddrs.h>
#include <net/if.h>
#include <fcntl.h>
#include <string.h>
#include <iostream>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <string>
#include <thread>
#include <chrono>
#include "rproc_app.h"

/* Definitions */
#define ADC_TEMP_STEP 0.0625

/* Types and classes */
class RemoteProc {
private:
    int proc_fd = -1;
    const std::string procNums[2] = {"0", "1"}; 
    std::string rproc_dev;
    uint16_t Rproc_AdcValues[2];
    char Rproc_Msg[64];
    uint8_t error;
public:
    RemoteProc(const std::string& rpmsgDev) {
        proc_fd = -1;
        error = 0;
        int rpmsg_name_fd = -1;
        int n = 0;
        char rproc_chrdev_name[64];
        std::string procId ="0";
        std::string rpmsg_path;
        for (uint8_t i = 0; i < RPMSG_NUM; i++)
        {
            rpmsg_path = "/sys/class/rpmsg/rpmsg" + procNums[i] + "/device/dst";
            rpmsg_name_fd = open(rpmsg_path.c_str(), O_RDONLY);
            if (rpmsg_name_fd < 0) {
                break; /* No more rpmsgs */
            }
            n = read(rpmsg_name_fd, rproc_chrdev_name, sizeof(rproc_chrdev_name));
            if (strncmp(rpmsgDev.data(), rproc_chrdev_name, n - 1 ) == 0)
            {
                procId = procNums[i];
                close(rpmsg_name_fd);
                break;
            }
            else
            {
                close(rpmsg_name_fd);
            }
        }
        rproc_dev = "/dev/rpmsg" + procId;
    }

    ~RemoteProc() {
    }
    bool init(void);

    void deinit(void);

    int Read_AdcChannels(void);

    uint16_t *Get_AdcArray(void);

    void Set_Error(uint8_t err);

    uint8_t Get_Error(void);
};

/* Static and global variables */
static const std::string RpMsg_GetAdc = "GET_ADC_DATA";

static RemoteProc remoteProcR5("0xf");

/* Static functions */
bool RemoteProc::init(void) {
    std::cout << "Check if core is running \n";
    proc_fd = open(rproc_dev.c_str(), O_RDWR);
    if (proc_fd < 0) {
        perror("open");
        return false;
    }
    std::cout << "Core started and connected rproc msg \n";
    return true;
}

void RemoteProc::deinit(void)
{
    if (proc_fd != -1) {
        close(proc_fd);
    }
}

int RemoteProc::Read_AdcChannels(void)
{
    int ret;
    int n;
    std::string adc_string_value;
    uint16_t adc_val_u16;
    
    /* Request Adc read from r5 core */
    n = write(proc_fd, RpMsg_GetAdc.c_str(), RpMsg_GetAdc.size());
    if (n <0) {
        perror("write");
        return n;
    }
    /* Wait for the answer of m4 core */
    n = read(proc_fd, Rproc_Msg, sizeof(Rproc_Msg));
    if (n < 0 ) {
        perror("read");
        return n;
    }

    ret = 0;
    char* posTmp = strstr(Rproc_Msg, "Adc0:");
    if (posTmp == nullptr)
    {
        ret = -2;
    }
    else
    {
        Rproc_AdcValues[0] = atoi(posTmp + 5);
    }
    posTmp = nullptr;
    posTmp = strstr(Rproc_Msg, "Adc1:");
    if (posTmp == nullptr)
    {
        ret = -2;
    }
    else
    {
        Rproc_AdcValues[1] = atoi(posTmp + 5);
    }
    return ret;
}

void RemoteProc::Set_Error(uint8_t err)
{
    error = err;
}

uint8_t RemoteProc::Get_Error(void)
{
    return error;
}

uint16_t* RemoteProc::Get_AdcArray(void) 
{
    return Rproc_AdcValues;
}

/* C external functions*/
extern "C" int Rproc_App_Init(void) {

    if (!remoteProcR5.init()){
        return -1;
    }
    return 0;
}

extern "C" void Rproc_App_DeInit(void) {
    remoteProcR5.deinit();
}

extern "C" uint16_t * Rproc_Get_AdcArray(void) {
    int n = remoteProcR5.Read_AdcChannels();
    if (n < 0) {
        remoteProcR5.Set_Error(1);
        return nullptr;
    }
    return remoteProcR5.Get_AdcArray();
}
