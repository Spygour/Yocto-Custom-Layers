/* Includes */
#include "server_app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <thread>
#include <chrono>
#include <vector>
#include <string>
#include "../rproc_app/rproc_app.h"
#include "../movement_tracker/movement_tracker.h"
#include "../board_temp/board_temp.h"
#include <pthread.h>
#include <unistd.h>
#include <cstdio>
#include <atomic>
#include <fcntl.h>
#include <signal.h>
#include <semaphore.h>

#define SERVER_PORT 5000u
#define BUFFER_SIZE 1024u
#define ESP_BUFFER_SIZE 256
#define CLIENT_NUMBER (uint8_t)5
#define USER_CLIENT (uint8_t)0
#define ESP32_CLIENT (uint8_t)1
#define NOT_USED (uint8_t)2

#define LOGIN_FAIL (uint8_t)0
#define EXIT_ALERT (uint8_t)1
#define OK_RESPONSE (uint8_t)2
#define ESP_REQUEST (uint8_t)3
/* Function declarations */

/* Definitions */

/* Data types */
typedef enum 
{
    EXIT_STATE = -1,
    LOGIN_STATE = 0,
    USER_STATE = 1,
    ESP32P4_STATE = 2,
    WRITE_STATE = 3,
    READ_STATE = 4
}server_app_thread_state_t;

typedef enum
{
    WAIT_START,
    GET_ANSWER,
    EVAL_APP,
    ESP_EXIT,
}server_app_esp_state_t;

typedef struct
{
    uint32_t dataSize;
    uint32_t dataFilled;
    bool     isWrite;
}server_app_client_transaction_cfg_t;

typedef struct
{
    char* buffer;
    uint32_t buffer_size;
}esp_packet_t;

typedef struct 
{
    pthread_t thread;
    server_app_thread_state_t thread_state;
    int client_fd;
    char *buffer;
    const uint8_t index;
    uint8_t type;
    bool task_active;
    server_app_client_transaction_cfg_t *transaction;
}server_app_client_ctrl_t;

struct ClientCredentials
{
    std::string name;
    std::string password;
    int *socket;
    volatile bool active;
};

class ServerInstance {
    private:
        int server_fd;
        struct sockaddr_in server_addr;
        int opt;
        uint8_t last_client_active;
        pthread_t server_thread;
    public:
    bool server_error;
    ServerInstance(void) {
        /* Initialize them to avoid false closes */
        server_fd = -1;
        server_error = false;
        last_client_active = 0;
        memset(&server_addr, 0, sizeof(server_addr));
        
        server_addr.sin_family = AF_INET;

        /* Accept connections on any interface */
        server_addr.sin_addr.s_addr = INADDR_ANY;

        /* Port */
        server_addr.sin_port = htons(SERVER_PORT);

        /* Allow reuse of the address */
        opt = 1;
    }

    ~ServerInstance() {
    }

    int init(void);

    int find_clients(void);

    bool user_check_adc_characteristic(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg);

    bool user_read_movement(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg);

    bool user_read_temperature(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg);

    bool user_read_esp32p4(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg);

    bool check_exit(char* buffer);

    void stop(void);

    int print_ipAddress(void);

    int client_read(server_app_client_ctrl_t* client_ptr);

    int client_write(server_app_client_ctrl_t* client_ptr);
};

/* Function declarations */
static void* client_thread(void* arg);

/* Variables */
std::vector<ClientCredentials> server_app_clients = {
    {"Spyraras", "spygour\n", NULL, false},
    {"Esp32P4", "esp_pass0\n", NULL, false} 
};
static char client0_buffer[BUFFER_SIZE];
static char client1_buffer[BUFFER_SIZE];
static char esp32p4_buffer[ESP_BUFFER_SIZE];
static server_app_client_transaction_cfg_t client_transaction_cfg[CLIENT_NUMBER];
static sem_t esp_request_sem;
static sem_t esp_response_sem;
static esp_packet_t esp_packet = 
{
    esp32p4_buffer,
    0
};

server_app_client_ctrl_t client_ctrl[CLIENT_NUMBER] = {
    {
        .buffer = client0_buffer,
        .index = 0,
        .type = NOT_USED,
        .transaction = &client_transaction_cfg[0],
    },
    {
        .buffer = client1_buffer,
        .index = 1,
        .type = NOT_USED,
        .transaction = &client_transaction_cfg[1]
    },
    {
        .buffer = client0_buffer,
        .index = 2,
        .type = NOT_USED,
        .transaction = &client_transaction_cfg[2],
    },
    {
        .buffer = client1_buffer,
        .index = 3,
        .type = NOT_USED,
        .transaction = &client_transaction_cfg[3]
    },
    {
        .buffer = client0_buffer,
        .index = 4,
        .type = NOT_USED,
        .transaction = &client_transaction_cfg[4],
    },
};

static server_app_esp_state_t server_app_esp_st = WAIT_START;

std::vector<std::string> server_app_answers = {
    "Login failed, please check\n",
    "Exiting Server is shutting down\n",
    "OK\n",
    "GET_ESPP4_DATA\n"
};
ServerInstance server;
static server_app_thread_state_t client_thread_state[CLIENT_NUMBER] = {LOGIN_STATE, LOGIN_STATE};
volatile sig_atomic_t server_shutdown = 0;
/* Static functions */
static bool esp32p4_check_stop(server_app_client_ctrl_t *client_ptr)
{
    if (server.check_exit(client_ptr->buffer))
    {
         /* Prepare the transaction write */
        memcpy(client_ptr->buffer, server_app_answers[EXIT_ALERT].data(), server_app_answers[EXIT_ALERT].size());
        client_ptr->transaction->dataSize = server_app_answers[EXIT_ALERT].size();
        client_ptr->transaction->isWrite = true;
        client_ptr->type = NOT_USED;
        client_ptr->thread_state = WRITE_STATE;
        return true;
    }
    else
    {
        return false;
    }
}

static void* server_main_thread(void* parameters)
{
    while(!server.server_error)
    {
        int clients_status = server.find_clients();
        if (clients_status <0)
        {
            server.server_error = true;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    server.stop();
}

static void client_login_main(server_app_client_ctrl_t *client_ptr)
{
    std::string expected;
    std::string message;
    uint32_t dataTaken = client_ptr->transaction->dataSize;
    client_ptr->buffer[dataTaken] = '\0';
    message = client_ptr->buffer;
    int client_num = -1;
    for (uint8_t i = 0; i < CLIENT_NUMBER; i++) {
        if (server_app_clients[i].active)
        {
            continue;
        }
        expected = "LOGIN " + server_app_clients[i].name + " " + server_app_clients[i].password;
        if (message.rfind(expected, 0) == 0) {
            server_app_clients[i].socket = &client_ptr->client_fd;
            server_app_clients[i].active = true;
            client_ptr->type = (int)i;
            break;
        }
    }
    if (client_ptr->type == NOT_USED)
    {
        /* Prepare the transaction write */
        memcpy(client_ptr->buffer, server_app_answers[LOGIN_FAIL].data(), server_app_answers[LOGIN_FAIL].size());
        client_ptr->transaction->dataSize = server_app_answers[LOGIN_FAIL].size();
        client_ptr->type = NOT_USED;
    }
    else
    {
        memcpy(client_ptr->buffer, server_app_answers[OK_RESPONSE].data(), server_app_answers[OK_RESPONSE].size());
        client_ptr->transaction->dataSize = server_app_answers[OK_RESPONSE].size();
    }
    client_ptr->transaction->isWrite = true;
    client_ptr->thread_state = WRITE_STATE;
}

static void esp32p4_main(server_app_client_ctrl_t *client_ptr)
{
    switch(server_app_esp_st)
    {
        case WAIT_START:
        {
            /* Semaphore wait */
            sem_wait(&esp_request_sem);
            server_app_esp_st = GET_ANSWER;
            /* Prepare the data for request from esp */
            memcpy(client_ptr->buffer, server_app_answers[ESP_REQUEST].data(), server_app_answers[ESP_REQUEST].size());
            client_ptr->transaction->dataSize = server_app_answers[ESP_REQUEST].size();
            client_ptr->thread_state = WRITE_STATE;
        }
        break;

        case GET_ANSWER:
        {
            server_app_esp_st = EVAL_APP;
            client_ptr->thread_state = READ_STATE;
        }
        break;

        case EVAL_APP:
        {
            if (esp32p4_check_stop(client_ptr))
            {
                memcpy(client_ptr->buffer, server_app_answers[EXIT_ALERT].data(), server_app_answers[EXIT_ALERT].size());
                client_ptr->transaction->dataSize = server_app_answers[OK_RESPONSE].size();
                client_ptr->thread_state = WRITE_STATE;
            }
            else
            {
                /* Store the data */
                memcpy(esp_packet.buffer, client_ptr->buffer, client_ptr->transaction->dataSize);
                esp_packet.buffer_size = client_ptr->transaction->dataSize;
                /* Send back the semaphore */
                sem_post(&esp_response_sem);
                server_app_esp_st = WAIT_START;
                memcpy(client_ptr->buffer, server_app_answers[OK_RESPONSE].data(), server_app_answers[OK_RESPONSE].size());
                client_ptr->transaction->dataSize = server_app_answers[OK_RESPONSE].size();
                client_ptr->thread_state = WRITE_STATE;
            }
        }
        break;
        
        case ESP_EXIT:
        {
            server_app_esp_st = WAIT_START;
            client_ptr->thread_state = EXIT_STATE;
        }
        default:
        break;
    }
}

static void user_main(server_app_client_ctrl_t *client_ptr)
{
    if (client_ptr->transaction->isWrite)
    {
        /* We jump from a response we must read now */
        client_ptr->transaction->isWrite = false;
        client_ptr->thread_state = READ_STATE;
    }
    else
    {
        if (server.user_read_movement(client_ptr->buffer,
                                        client_ptr->transaction))
        {
            client_ptr->thread_state = WRITE_STATE;
            return;
        }

        if (server.user_check_adc_characteristic(client_ptr->buffer,
                                        client_ptr->transaction))
        {
            client_ptr->thread_state = WRITE_STATE;
            return;
        }

        if (server.user_read_temperature(client_ptr->buffer,
                                        client_ptr->transaction))
        {
            client_ptr->thread_state =  WRITE_STATE;
            return;
        }

        if(server.user_read_esp32p4(client_ptr->buffer,
                                        client_ptr->transaction))
        {
            client_ptr->thread_state = WRITE_STATE;
            return;
        }

        if (server.check_exit(client_ptr->buffer))
        {
             /* Prepare the transaction write */
            memcpy(client_ptr->buffer, server_app_answers[EXIT_ALERT].data(), server_app_answers[EXIT_ALERT].size());
            client_ptr->transaction->dataSize = server_app_answers[EXIT_ALERT].size();
            client_ptr->transaction->isWrite = true;
            client_ptr->type = NOT_USED;
            client_ptr->thread_state = WRITE_STATE;
            return;
        }
        /* We jump from a response we must read now */
        client_ptr->transaction->isWrite = false;
        client_ptr->thread_state = READ_STATE;
    }
}

/* Class functions */
int ServerInstance::init(void) {
    /* Create TCP socket */
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    if (setsockopt(server_fd,
               SOL_SOCKET,
               SO_REUSEADDR,
               &opt,
               sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }
        
    /* Bind */
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    /* Start listening */
    if (listen(server_fd, 5) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }
    int flags = fcntl(server_fd, F_GETFL, 0);

    if (flags < 0) {
        perror("fcntl F_GETFL");
        return 1;
    }

    if (fcntl(server_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        perror("fcntl F_SETFL");
        return 1;
    }
    pthread_create(&server_thread, nullptr, server_main_thread, NULL);
    return 0;
}

int ServerInstance::find_clients(void) {
    if (server_shutdown==1)
    {   
        return -2;
    }
    if (client_ctrl[last_client_active].task_active)
    {
        return 0;
    }
    client_ctrl[last_client_active].client_fd = accept(server_fd, NULL, NULL);

    if (client_ctrl[last_client_active].client_fd < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK)
        {
            perror("accept");
            return -1;
        }
    }
    /* Make non block the read and writes */
    int flags = fcntl(client_ctrl[last_client_active].client_fd, F_GETFL, 0);
    fcntl(client_ctrl[last_client_active].client_fd, F_SETFL, flags | O_NONBLOCK);

    /* Prepare the read */
    client_ctrl[last_client_active].transaction->isWrite = false;
    client_ctrl[last_client_active].task_active = true;
    client_ctrl[last_client_active].thread_state = READ_STATE;
    last_client_active  = (last_client_active + 1) % CLIENT_NUMBER;
    pthread_create(&client_ctrl[last_client_active].thread, nullptr, client_thread, (void*)&client_ctrl[last_client_active].index);
    return 1;
}

void ServerInstance::stop(void) 
{
    if (server_fd != -1) {
        close(server_fd);
    }
    /* DeInit the Rproc too */
    Rproc_App_DeInit();

    /* DeInit the gpio kernel */
    MovementTracker_App_DeInit();

    /* DeInit the board temp i2c handler */
    BoardTemp_DeInit();
}

int ServerInstance::print_ipAddress(void) {
    struct ifaddrs *ifaddr = nullptr;

    bool address_found = false;

    /* Try to get the actual ip address */
    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return 1;
    }
    /* When the name is equal with wlan and address exists and is ethernet ip type*/
    for (struct ifaddrs *ifa = ifaddr;ifa != nullptr;ifa = ifa->ifa_next) {

        if (ifa->ifa_addr == nullptr)
            continue;

        if (strcmp(ifa->ifa_name, "wlan0") != 0)
            continue;

        if (ifa->ifa_addr->sa_family != AF_INET)
            continue;

        /* Store the actual ip and port */
        struct sockaddr_in *addr =
            (struct sockaddr_in *)ifa->ifa_addr;

        char ip[INET_ADDRSTRLEN];

        inet_ntop(AF_INET,
                &addr->sin_addr,
                ip,
                sizeof(ip));

        printf("Server IP: %s\n", ip);
        printf("Server port: %d\n", SERVER_PORT);
        address_found = true;
        break;
    }

    /* Free the malloced ifaddr */
    freeifaddrs(ifaddr);
    if (address_found == false)
    {
        printf("Failed to get the address\n");
        return 2;
    }
    else
    {
        printf("Server is listening\n");
    }
    return 0; 
}

bool ServerInstance::user_check_adc_characteristic(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg) {
    std::string message;

    char *buffer_ptr = strstr(buffer, "read adc data\n");
    if (buffer_ptr == nullptr)
    {
        return false;
    }
    uint16_t *adc = Rproc_Get_AdcArray();
    if (adc == nullptr) 
    {
        message = "Adcs failed to be read try again\n";
    }
    else
    {
        message = "Adc0: " + std::to_string(adc[0]) + " ";
        message += "Adc1: " + std::to_string(adc[1]) + "\n";
    }
    memcpy(buffer, message.data(), message.size());
    transaction_cfg->dataSize = message.size();
    transaction_cfg->isWrite = true;
    return true;
}

bool ServerInstance::user_read_movement(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg) {
    char *buffer_ptr = strstr(buffer, "read move info\n");
    std::string message = "Failed to get movement info\n";
    int len = 0;
    if (buffer_ptr == nullptr)
    {
        return false;
    }
    ssize_t movement_size;
    char *movementInfo = MovementTracker_App_GetInfo(&movement_size);
    if (movementInfo == nullptr)
    {
        memcpy(buffer, message.data(), message.size());
        transaction_cfg->dataSize = message.size();
    }
    else
    {
        memcpy(buffer, movementInfo, movement_size);
        transaction_cfg->dataSize = movement_size;
    }
    transaction_cfg->isWrite = true;
    return true;
}

bool ServerInstance::user_read_temperature(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg) {
    char *buffer_ptr = strstr(buffer, "read temperature\n");
    std::string message;
    int len = 0;
    if (buffer_ptr == nullptr)
    {
        return false;
    }
    BoardTemp_Info_t board_info;
    bool read_temp_flag = BoardTemp_GetTemp(&board_info);
    if (read_temp_flag)
    {
        message = "Soc: " + std::to_string(board_info.soc_temp) + " ";
        message +=  "DDR4: " + std::to_string(board_info.ddr4_temp) + "\n";
    }
    else
    {
        message = "Failed to get temperature info";
    }
    memcpy(buffer, message.data(), message.size());
    transaction_cfg->dataSize = message.size();
    transaction_cfg->isWrite = true;
    return true;
}

bool ServerInstance::user_read_esp32p4(char* buffer, server_app_client_transaction_cfg_t *transaction_cfg) {
    char *buffer_ptr = strstr(buffer, "read esp32p4\n");
    std::string message;
    int len = 0;
    if (buffer_ptr == nullptr)
    {
        return false;
    }
    /* Tell to esp that data is ready */
    sem_post(&esp_request_sem);
    sem_wait(&esp_response_sem);
    memcpy(buffer, esp_packet.buffer, esp_packet.buffer_size);
    transaction_cfg->dataSize = esp_packet.buffer_size;
    transaction_cfg->isWrite = true;
    return true;
}

bool ServerInstance::check_exit(char* buffer)
{
    char *buffer_ptr = strstr(buffer, "disconnect please\n");

    if (buffer_ptr == nullptr)
    {
        return false;
    }
    return true;
}

int ServerInstance::client_write(server_app_client_ctrl_t* client_ptr)
{
    int ret = 0;
    uint32_t index = client_ptr->transaction->dataFilled;

    int len =  send(client_ptr->client_fd, 
                    &client_ptr->buffer[index], 
                    client_ptr->transaction->dataSize - index, 0);

    if (len > 0)
    {
        index += len;
        if (index >= client_ptr->transaction->dataSize)
        {
            /* Reset back */
            client_ptr->transaction->dataFilled = 0;
            ret = 1;
        }
        else
        {
            client_ptr->transaction->dataFilled = index;
        }
    }
    else if (len < 0)
    {
        if (errno != EAGAIN && errno != EWOULDBLOCK) 
        {
            ret = 2;  
        } 
    }
    return ret;
}

int ServerInstance::client_read(server_app_client_ctrl_t* client_ptr)
{
    int ret = 0;
    uint32_t index = client_ptr->transaction->dataFilled;

    int len =  recv(client_ptr->client_fd, 
                    &client_ptr->buffer[index], 
                    BUFFER_SIZE - index, 0);

    if (len > 0)
    {
        index += len;
        if (index >= BUFFER_SIZE) /* Overflow detected */
        {
            ret = 2;
        }
        else
        {
            if (client_ptr->buffer[index -1] == '\n')
            {
                client_ptr->transaction->dataSize = index;
                /* Reset back */
                client_ptr->transaction->dataFilled = 0;
                ret = 1; 
            }
            else
            {
                client_ptr->transaction->dataFilled = index;
            }
        }
    }
    else if (len < 0)
    {
        if (errno != EAGAIN && errno != EWOULDBLOCK) 
        {
            ret = 2;  
        } 
    }
    else
    {
        ret = 2; /* Peer closed connection */
    }
    return ret;
}

/* Global functions */
static void* client_thread(void* arg)
{
    int client_ctrl_idx = *(uint8_t*)arg;

    while (client_ctrl[client_ctrl_idx].thread_state != EXIT_STATE) {
        if (server_shutdown == 1)
        {
            /* Prepare the transaction write */
            memcpy(client_ctrl[client_ctrl_idx].buffer, server_app_answers[EXIT_ALERT].data(), server_app_answers[EXIT_ALERT].size());
            client_ctrl[client_ctrl_idx].transaction->dataSize = server_app_answers[EXIT_ALERT].size();
            client_ctrl[client_ctrl_idx].transaction->isWrite = true;
            client_ctrl[client_ctrl_idx].type = NOT_USED;
            client_ctrl[client_ctrl_idx].thread_state = WRITE_STATE;
        }
        switch (client_ctrl[client_ctrl_idx].thread_state)
        {
            case WRITE_STATE:
            {
                int client_write_stat = server.client_write(&client_ctrl[client_ctrl_idx]);
                if (client_write_stat == 1)
                {
                    if (client_ctrl[client_ctrl_idx].type == NOT_USED)
                    {
                        server_app_clients[client_ctrl[client_ctrl_idx].type].active = false;
                        client_ctrl[client_ctrl_idx].thread_state = EXIT_STATE; /* Sending data and not used? Exit state */
                    }
                    else
                    {
                        client_ctrl[client_ctrl_idx].thread_state = (server_app_thread_state_t)(client_ctrl[client_ctrl_idx].type + 1);
                    }
                }
                else if (client_write_stat == 2)
                {
                    client_ctrl[client_ctrl_idx].type = NOT_USED;
                    server_app_clients[client_ctrl[client_ctrl_idx].type].active = false;
                    client_ctrl[client_ctrl_idx].thread_state = EXIT_STATE;
                }
            }
            break;

            case READ_STATE:
            {
                int client_read_stat = server.client_read(&client_ctrl[client_ctrl_idx]);
                if (client_read_stat == 1)
                {
                    if (client_ctrl[client_ctrl_idx].type == NOT_USED)
                    {
                        client_ctrl[client_ctrl_idx].thread_state = LOGIN_STATE; /* Its the first time we read so go to login */
                    }
                    else
                    {
                        client_ctrl[client_ctrl_idx].thread_state = (server_app_thread_state_t)(client_ctrl[client_ctrl_idx].type + 1);
                    }
                }
                else if (client_read_stat == 2)
                {
                    client_ctrl[client_ctrl_idx].type = NOT_USED;
                    client_ctrl[client_ctrl_idx].thread_state = EXIT_STATE;
                }
            }
            break;

            case LOGIN_STATE:
            {
                client_login_main(&client_ctrl[client_ctrl_idx]);
            }
            break;

            case USER_STATE:
            {
                user_main(&client_ctrl[client_ctrl_idx]);
            }
            break;

            case ESP32P4_STATE:
            {
                /* Here we write the esp handler path */
                esp32p4_main(&client_ctrl[client_ctrl_idx]);
            }
            break;

        
            default:
                break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    client_ctrl[client_ctrl_idx].task_active = false;
    close(client_ctrl[client_ctrl_idx].client_fd);
    return nullptr;
}

void handle_sigint(int sig)
{
    server_shutdown = 1;
}

/* Functions */
extern "C" int ServerApp_Init(void)
{
    signal(SIGINT, handle_sigint);
    sem_init(&esp_request_sem, 0, 0);
    sem_init(&esp_response_sem, 0, 0);
    for (uint8_t i = 0; i < 20; i++)
    {
        if (server.print_ipAddress() != 0)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(400));
        }
        else
        {
            i = 20;
        }
    }

    if (server.init() != 0) return 1;

    printf("Server has initialized \n");

    return 0;
}
