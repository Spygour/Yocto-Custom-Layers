/* Includes */
#include "wifi_connect.h"
#include <ifaddrs.h>
#include <net/if.h>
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
#include <thread>
#include <chrono>

/* Types */
class WpaController {
private:
    int sock_fd = -1;
    std::string local_path;
    std::string dest_path;

public:
    WpaController(const std::string& interface) {
        dest_path = "/var/run/wpa_supplicant/" + interface;
        // Unique local socket path for our app
        local_path = "/tmp/wpa_ctrl_" + std::to_string(getpid());
    }

    ~WpaController() {
        if (sock_fd != -1) {
            close(sock_fd);
            unlink(local_path.c_str());
        }
    }

    bool init() {
        bool wpa_exists = false;
        /* Create the wpa_supplicant folder */
        if (mkdir("/var/run/wpa_supplicant", 0755) != 0){
            if (errno != EEXIST)
            {
                perror("mkdir /var/run/wpa_supplicant");
                return false;
            }
            else
            {
                wpa_exists = true;
            }
        }

        /* Start the wpa supplicant */
        pid_t pid = fork();

        if ((pid == 0) && (!wpa_exists)){
            printf("Prepare to run the wpa_supplicant\n");
            execl("/usr/sbin/wpa_supplicant",
                  "wpa_supplicant",
                  "-B",
                  "-i", "wlan0",
                  "-c", "/etc/wpa_supplicant.conf",
                  "-C", "/var/run/wpa_supplicant",
                  NULL);
            
            _exit(1);
        }

        /* Create a socket */
        sock_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
        if (sock_fd < 0) {
            std::cerr << "Failed to create socket\n";
            return false;
        }

        struct sockaddr_un local;
        std::memset(&local, 0, sizeof(local));
        local.sun_family = AF_UNIX;
        std::strncpy(local.sun_path, local_path.c_str(), sizeof(local.sun_path) - 1);

        unlink(local_path.c_str());
        if (bind(sock_fd, (struct sockaddr*)&local, sizeof(local)) < 0) {
            std::cerr << "Failed to bind socket\n";
            return false;
        }

        /* Check that wpa supplicant is started */
        bool socket_ready = false;

        for (int i = 0; i < 50; i++) {
            if (access(dest_path.c_str(), F_OK) == 0) {
                socket_ready = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (!socket_ready) {
            std::cerr << "wpa_supplicant socket did not appear\n";
            return false;
        }
        
        /* Connect to wpa_supplicant socket */
        struct sockaddr_un dest;
        std::memset(&dest, 0, sizeof(dest));
        dest.sun_family = AF_UNIX;
        std::strncpy(dest.sun_path, dest_path.c_str(), sizeof(dest.sun_path) - 1);

        if (connect(sock_fd, (struct sockaddr*)&dest, sizeof(dest)) < 0) {
            std::cerr << "Failed to connect to wpa_supplicant socket\n";
            return false;
        }
        printf("Socket is bind and connected with the wifi");
        return true;
    }

    std::string sendCommand(const std::string& command) {
        if (send(sock_fd, command.c_str(), command.length(), 0) < 0) {
            return "ERROR: Send failed";
        }

        char buffer[2048];
        std::memset(buffer, 0, sizeof(buffer));
        int len = recv(sock_fd, buffer, sizeof(buffer) - 1, 0);
        if (len < 0) {
            return "ERROR: Receive failed";
        }
        return std::string(buffer, len);
    }

    bool waitForConnection() {
        for (int i = 0; i < 50; i++) {

            std::string state = sendCommand("STATUS");

            if (state.find("wpa_state=COMPLETED") != std::string::npos) {
                std::cout << "WiFi connected!\n";
                return true;
            }

            std::cout << "Waiting for WiFi...\n";

            std::this_thread::sleep_for(
                std::chrono::milliseconds(200));
        }

        std::cerr << "WiFi connection timeout\n";
        return false;
    }
};

/* Global functions */
extern "C" int Wifi_Init(void) {
    WpaController wpa("wlan0"); // Replace with your wifi interface
    if (!wpa.init()) return 1;

    // 1. Ping the daemon to ensure it is alive
    std::cout << "Ping: " << wpa.sendCommand("PING") << "\n";

    // 2. Add a new network profile slot
    std::string net_id = wpa.sendCommand("ADD_NETWORK");
    std::cout << "Allocated Network ID: " << net_id << "\n";
    
    // Clean trailing newlines from net_id if any
    if (!net_id.empty() && net_id.back() == '\n') net_id.pop_back();

    // 3. Configure the network SSID and Password
    wpa.sendCommand("SET_NETWORK " + net_id + " ssid \"INALAN_2.4G_4NhhQy\"");
    wpa.sendCommand("SET_NETWORK " + net_id + " psk \"Blek1312!\"");

    // 4. Connect to the network
    std::cout << "Select Network: " << wpa.sendCommand("SELECT_NETWORK " + net_id) << "\n";
    wpa.sendCommand("ENABLE_NETWORK " + net_id);
    wpa.sendCommand("REASSOCIATE");

    if (!wpa.waitForConnection())
        return 1;

    std::cout << "WiFi is connected!\n";

    return 0;
}
